#include "iniciar_conexiones_kernel_scheduler.h"
#include "scheduler_gestor.h"      

#include "colas_estados.h"
#include "manejo_pcb.h"
#include "corto_plazo.h"
#include "recursos.h"
#include "utils.h"
#include <commons/string.h>
#include <stdlib.h>
#include <string.h>

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    while(1) {
        // Nos quedamos esperando que la CPU (o IO) nos mande un código de operación
        int cod_op = recibir_operacion(socket_cliente);

        if (cod_op == -1) {
            log_warning(logger_scheduler, "El cliente se ha desconectado (Socket: %d).", socket_cliente);
            break; // Rompemos el while para que el hilo termine y muera limpiamente
        }

        switch (cod_op) {
            case IO_REQUEST_SLEEP:
            case IO_REQUEST_STDIN:
            case IO_REQUEST_STDOUT:
                // ─── RECEPCIÓN DE PETICIÓN I/O ───
                log_info(logger_scheduler, "Syscall de I/O interceptada (Operación: %d).", cod_op);
                procesar_bloqueo_io(socket_cliente, cod_op);
                break;
            case MUTEX_LOCK: {
                // Suponiendo que la CPU manda el nombre del recurso como un string en el paquete
                t_list* paquete = recibir_paquete(socket_cliente);
                char* recurso_pedido = string_duplicate(list_get(paquete, 0));
                
                log_info(logger_scheduler, "Interceptada syscall MUTEX_LOCK para: %s", recurso_pedido);
                lock_recurso(recurso_pedido, socket_cliente);
                
                free(recurso_pedido);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }

            case MUTEX_UNLOCK: {
                t_list* paquete = recibir_paquete(socket_cliente);
                char* recurso_liberar = string_duplicate(list_get(paquete, 0));
                
                log_info(logger_scheduler, "Interceptada syscall MUTEX_UNLOCK para: %s", recurso_liberar);
                unlock_recurso(recurso_liberar, socket_cliente);
                
                free(recurso_liberar);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
            case PROCESO_TERMINADO:
                // (Para la Fase de finalización - Lo dejamos preparado)
                log_info(logger_scheduler, "La CPU solicita finalizar un proceso.");
                procesar_fin_proceso(socket_cliente);
                break;

            default:
                log_warning(logger_scheduler, "Operación desconocida o no manejada aún: %d", cod_op);
                break;
        }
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

void procesar_bloqueo_io(int socket_cpu, op_code motivo_io) {
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    // (Extracción del PID...)

    // 1. Agarrar el PCB de esta CPU específica
    t_pcb* pcb_bloqueado = obtener_pcb_por_socket(socket_cpu);

    if(pcb_bloqueado != NULL) {
        // 2 y 3. Cambio de estado y Log (Asumiendo que tenés logger_scheduler disponible)
        t_estado estado_anterior = pcb_bloqueado->estado;
        pcb_bloqueado->estado = BLOCK;
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado BLOCK", pcb_bloqueado->pid, estado_a_string(estado_anterior));

        // 4. Encolar en la cola de IO que corresponda
        switch(motivo_io) {
            case IO_REQUEST_SLEEP:  encolar_en_block_sleep(pcb_bloqueado);  break;
            case IO_REQUEST_STDIN:  encolar_en_block_stdin(pcb_bloqueado);  break;
            case IO_REQUEST_STDOUT: encolar_en_block_stdout(pcb_bloqueado); break;
            default: break;
        }

        // TODO: Mandar el pedido al módulo IO (Socket IO)
    }

    // 5. ¡LA CPU QUEDÓ LIBRE! Avisamos al Corto Plazo
    registrar_cpu_libre(socket_cpu);

    list_destroy_and_destroy_elements(paquete_cpu, free);
}

void procesar_fin_proceso(int socket_cpu) {
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    // (Extracción del PID...)

    t_pcb* pcb_terminado = obtener_pcb_por_socket(socket_cpu);

    if(pcb_terminado != NULL) {
        t_estado estado_anterior = pcb_terminado->estado;
        pcb_terminado->estado = EXIT;
         log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pcb_terminado->pid, estado_a_string(estado_anterior));
        log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de SUCCESS", pcb_terminado->pid);
        
        destruir_pcb(pcb_terminado);
    }

    // ¡LA CPU QUEDÓ LIBRE! Avisamos al Corto Plazo
    registrar_cpu_libre(socket_cpu);

    list_destroy_and_destroy_elements(paquete_cpu, free);
}