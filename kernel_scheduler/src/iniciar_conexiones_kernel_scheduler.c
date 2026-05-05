#include "iniciar_conexiones_kernel_scheduler.h"
#include "scheduler_gestor.h"      
#include "utils.h" 

#include "colas_estados.h"
#include "pcb.h"

#include <stdlib.h>

// (generador de PIDs)
uint32_t generador_pid = 0;

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    while(1) {
        // TODO: int cod_op = recibir_operacion(socket_cliente); 
        // if (cod_op == -1) break; 
        
        break; // Borrar cuando se implemente la recepción de mensajes
    }

    log_info(logger_scheduler, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}


void inicializar_gestor(char* path_config)
 {

    // leemos el archivo de configuración
    config_scheduler = config_create(path_config);
    if (config_scheduler == NULL) {
        log_error(logger_scheduler, "Error Fatal: No se encontró el archivo config de scheduler.");
        exit(EXIT_FAILURE); 
    }

    // crgamos las variables globales
    puerto_escucha          = config_get_string_value(config_scheduler, "PUERTO_ESCUCHA");
    ip_memoria              = config_get_string_value(config_scheduler, "IP_MEMORIA");
    puerto_memoria          = config_get_string_value(config_scheduler, "PUERTO_MEMORIA");
    planification_algorithm = config_get_string_value(config_scheduler, "PLANIFICATION_ALGORITHM");
    quantum                 = config_get_int_value(config_scheduler, "QUANTUM");
    log_level               = config_get_string_value(config_scheduler,"LOG_LEVEL");
    queues_algorithms       = config_get_array_value(config_scheduler, "QUEUES_ALGORITHMS");    
    rr_quantum              = config_get_int_value(config_scheduler, "RR_QUANTUM");
    queue_preemption        = config_get_string_value(config_scheduler, "QUEUE_PREEMPTION");   // Lo podés leer como string y después evaluarlo
    suspension_timeout      = config_get_int_value(config_scheduler, "SUSPENSION_TIMEOUT");

    log_info(logger_scheduler, "Configuración cargada correctamente.");
    log_info(logger_scheduler, "Algoritmo: %s | Quantum: %d", planification_algorithm, quantum);
}

void inicializar_proceso_inicial(char* path_script) {
    // 1. Creamos el PCB (PID 0)
    t_pcb* pcb_inicial = crear_pcb(generador_pid, path_script);
    generador_pid++; // El próximo proceso que nazca será el PID 1

    log_info(logger_scheduler, "## (%d) Se crea el proceso - Estado: NEW", pcb_inicial->pid);
    
    // 2. Lo mandamos a la cola usando tu Wrapper
    // (Esto automáticamente hace sem_post y avisa al hilo)
    encolar_en_new(pcb_inicial); 
}

void* hilo_planificador_largo_plazo(void* arg) {
    log_info(logger_scheduler, "Planificador de Largo Plazo iniciado.");

    while(1) {
        // El hilo duerme hasta que el semáforo avise que hay alguien en NEW
        sem_wait(&sem_procesos_new);
        
        // ─── 1. DESENCOLAR EL PCB DE NEW ───
        t_pcb* pcb_actual = desencolar_de_new();
        
        // ─── 2. ARMAR EL PAQUETE CREAR_PROCESO ───
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = CREAR_PROCESO; 
        
        // Agregamos PID
        agregar_a_paquete(paquete, &(pcb_actual->pid), sizeof(uint32_t));
        
        // Agregamos el Path (con el +1 obligatorio para el caracter nulo '\0')
        int tamanio_path = strlen(pcb_actual->path_script) + 1;
        agregar_a_paquete(paquete, pcb_actual->path_script, tamanio_path);

        // ─── 3. SECCIÓN CRÍTICA: COMUNICACIÓN CON MEMORIA ───
        pthread_mutex_lock(&mutex_socket_memoria); // Cerramos el candado
        
        enviar_paquete(paquete, socket_memoria);
        eliminar_paquete(paquete); // Liberamos la memoria del paquete ya enviado
        
        // Nos quedamos esperando la respuesta bloqueante de Kernel Memory
        int respuesta = recibir_operacion(socket_memoria);
        
        pthread_mutex_unlock(&mutex_socket_memoria); // Abrimos el candado rápido
        // ────────────────────────────────────────────────────
        
        // ─── 4. TRANSICIÓN A READY ───
        if(respuesta == RESPUESTA_OK) { 
            log_info(logger_scheduler, "Memoria confirmó estructuras para PID %d", pcb_actual->pid);
            
            // ¡La magia de la Fase 1! 
            // Esta función interna cambia el estado a READY, emite el Log obligatorio,
            // hace el lock de la cola READY, lo inserta, y hace el sem_post para el corto plazo.
            encolar_en_ready(pcb_actual); 
            
        } else {
            // Si la memoria falla o devuelve otro código, el proceso no puede nacer
            log_error(logger_scheduler, "Error de Kernel Memory al crear PID %d. Destruyendo...", pcb_actual->pid);
            destruir_pcb(pcb_actual);
        }
    }
    
    return NULL;
}