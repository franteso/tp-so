#include "largo_plazo.h"
#include "scheduler_gestor.h"
#include "colas_estados.h"
#include "manejo_pcb.h"
#include "utils.h"
#include <string.h>

// Inicializamos el generador para que el primer proceso sea el PID 0
uint32_t generador_pid = 0; 

void inicializar_proceso_inicial(char* path_script) {
    // 1. Creamos el PCB asignándole el PID actual y la ruta del script
    t_pcb* pcb_inicial = crear_pcb(generador_pid, path_script);
    
    // Incrementamos el generador para el próximo proceso que nazca
    generador_pid++; 

    log_info(logger_scheduler, "## (%d) Se crea el proceso - Estado: NEW", pcb_inicial->pid); // LOG boligatorio
    
    // 2. Lo mandamos a la cola NEW 
    encolar_en_new(pcb_inicial); 
}

void* hilo_planificador_largo_plazo(void* arg) {
    log_info(logger_scheduler, "Planificador de Largo Plazo iniciado.");

    while(1) {
        // esperar procesos en NEW
        // el hilo duerme sin consumir CPU hasta que haya algo en la cola
        sem_wait(&sem_procesos_new);
        
        t_pcb* pcb_actual = desencolar_de_new();
        
        // armar el paquete CREAR_PROCESO
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = CREAR_PROCESO; 
        
        // se agrega al paquete el PID (4 bytes)
        agregar_a_paquete(paquete, &(pcb_actual->pid), sizeof(uint32_t));
        
        // agregamos el Path (con el +1 obligatorio para el caracter nulo '\0')
        int tamanio_path = strlen(pcb_actual->path_script) + 1;
        agregar_a_paquete(paquete, pcb_actual->path_script, tamanio_path);

        // COMUNICACIÓN CON KERNEL MEMORY
        pthread_mutex_lock(&mutex_socket_memoria);
        
        enviar_paquete(paquete, socket_memoria);
        eliminar_paquete(paquete);
        
        // Nos quedamos esperando la respuesta bloqueante de Kernel Memory
        int respuesta = recibir_operacion(socket_memoria);
        
        pthread_mutex_unlock(&mutex_socket_memoria);
        
        // TRANSICIÓN A READY
        if(respuesta == RESPUESTA_OK) { 
            log_info(logger_scheduler, "Memoria confirmó estructuras para PID %d", pcb_actual->pid);
            
            // Esta función interna cambia el estado a READY, emite el Log obligatorio,
            // lo inserta en la cola y hace el sem_post para el corto plazo.
            encolar_en_ready(pcb_actual); 
            
        } else {
            log_error(logger_scheduler, "Error de Kernel Memory al crear PID %d. Destruyendo...", pcb_actual->pid);
            destruir_pcb(pcb_actual);
        }
    }
    
    return NULL;
}