#include "iniciar_conexiones_kernel_memory.h"
#include "op_KM.h"
#include "segmentacion.h"

void inicializar_gestor(char* path_config) {
    memory_config = config_create(path_config);
    if (memory_config == NULL) {
        log_error(logger_memory, "Error: No se pudo leer el archivo de configuracion.\n");
        exit(EXIT_FAILURE);
    }

    puerto_escucha      = config_get_string_value(memory_config, "PUERTO_ESCUCHA");
    log_level           = config_get_string_value(memory_config, "LOG_LEVEL");
    segment_max_size    = config_get_int_value(memory_config, "SEGMENT_MAX_SIZE");
    allocation_strategy = config_get_string_value(memory_config, "ALLOCATION_STRATEGY");
    instruction_delay   = config_get_int_value(memory_config, "INSTRUCTION_DELAY");
    compaction_delay    = config_get_int_value(memory_config, "COMPACTION_DELAY");
    scripts_basepath    = config_get_string_value(memory_config, "SCRIPTS_BASEPATH");

    log_info(logger_memory, "Configuración del Kernel Memory csocket_clientada correctamente.");
}

void* atender_cliente_memoria(void* socket_client) {
    // Extraemos el socket y liberamos la memoria que pedimos en el while
    int socket_cliente = *(int*)socket_client;
    free(socket_client);


    log_info(logger_memory, "Atendiendo a un nuevo cliente en el socket %d", socket_cliente);

        while (1) {
            int cod_op = recibir_operacion(socket_cliente);
            if (cod_op == -1) {
            log_warning(logger_memory, "Cliente desconectado del socket %d", socket_cliente);

            bool findStick(void* mstick) 
            {
            t_mem_stick* stick = (t_mem_stick*) mstick;
            return stick->socket == socket_cliente;
            }

            pthread_mutex_lock(&mutex_sticks);
            t_mem_stick* stick = list_remove_by_condition(sticks_conectados, findStick);
            pthread_mutex_unlock(&mutex_sticks);

        if (stick != NULL) {
            log_warning(logger_memory, "Memory Stick desconectado - memoria corrupta");
            t_paquete* paquete = crear_paquete();
            paquete->codigo_operacion = DESCONEXION_MSTICK;
            enviar_paquete(paquete, socket_scheduler);
            eliminar_paquete(paquete);
            free(stick);
            }
        break;
        }



        switch (cod_op) {
            case CREAR_PROCESO: {
                t_list* paquete = recibir_paquete(socket_cliente);
                op_crear_proceso(paquete, socket_cliente);
                break;
            }
            case FETCH_INSTRUCCION: {
                t_list* paquete = recibir_paquete(socket_cliente);
                op_fetch_instruccion(paquete, socket_cliente);
                break;
            }
            case LEER_MEMORIA: {
                t_list* paquete = recibir_paquete(socket_cliente);
                op_leer_memoria(paquete, socket_cliente);
                break;
            }
            case ESCRIBIR_MEMORIA: {
                t_list* paquete = recibir_paquete(socket_cliente);
                op_escribir_memoria(paquete, socket_cliente);
                break;
            }
            case CREACION_MSTICK :{
                t_list* paquete = recibir_paquete(socket_cliente);
                agregar_memoria(paquete, socket_cliente);
                break;
            }
            case HANDSHAKE_SCHEDULER: {
                socket_scheduler = socket_cliente;
                break;
            } 
            case CREAR_SEGMENTO: {
                t_list* paquete = recibir_paquete(socket_cliente);
                crear_segmento(paquete,socket_cliente);
                break;
            }
            case ELIMINAR_SEGMENTO: {
                t_list* paquete = recibir_paquete(socket_cliente);
                eliminar_segmento(paquete,socket_cliente);
                break;
            }
            default:
                log_warning(logger_memory, "Operacion desconocida en Kernel Memory: %d", cod_op);
                break;
        }
    }

    close(socket_cliente);
    return NULL;
}