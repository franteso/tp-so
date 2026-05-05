#include "iniciar_conexiones_kernel_scheduler.h"
#include "scheduler_gestor.h"      

#include "colas_estados.h"
#include "pcb.h"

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
    // Recibís el paquete y sacás el PID
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    uint32_t pid_recibido;
    memcpy(&pid_recibido, list_get(paquete_cpu, 0), sizeof(uint32_t));

    // =================================================================
    // TODO (Desarrollador B): 
    // 1. Agarrar el PCB desde tu variable 'pcb_en_ejecucion'
    // 2. Cambiarle el estado a BLOCK
    // 3. Imprimir el Log Obligatorio: "PID: X - Estado Anterior: EXEC - Estado Actual: BLOCK"
    // 4. Llamar a mis funciones encolar_en_block_... según el motivo_io
    // =================================================================

    list_destroy_and_destroy_elements(paquete_cpu, free);
}

void procesar_fin_proceso(int socket_cpu) {
    // 1. Recibimos el paquete de la CPU
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    
    // 2. Extraemos el PID del proceso que acaba de terminar
    uint32_t pid_recibido;
    memcpy(&pid_recibido, list_get(paquete_cpu, 0), sizeof(uint32_t));

    // =================================================================
    // TODO (Desarrollador B): 
    // 1. Agarrar el PCB desde tu variable 'pcb_en_ejecucion'
    // 2. Cambiarle el estado a EXIT
    // 3. Imprimir Log Obligatorio: "PID: X - Estado Anterior: EXEC - Estado Actual: EXIT"
    // 4. Llamar a la función destruir_pcb(pcb) del Desarrollador A
    // 5. Avisar al grado de multiprogramación que hay un espacio libre (si aplica)
    // =================================================================

    // 3. Limpiamos la memoria del paquete de red
    list_destroy_and_destroy_elements(paquete_cpu, free);
}