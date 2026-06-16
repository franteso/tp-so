#include "iniciar_conexiones_kernel_memory.h"
#include "op_KM.h"
#include "segmentacion.h"
#include "procesos.h"
#include "com_stick_swap.h"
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

    log_info(logger_memory, "Configuración del Kernel Memory cargada correctamente.");
}

void* atender_cliente_memoria(void* socket_client) {
    int socket_cliente = *(int*)socket_client;
    free(socket_client);

    int cod_op = recibir_operacion(socket_cliente);

    switch (cod_op) {
        case HANDSHAKE_SCHEDULER: {
            socket_scheduler = socket_cliente;
            list_destroy(recibir_paquete(socket_cliente)); 
            log_info(logger_memory, "## Kernel Scheduler Conectado - FD del socket: %d", socket_cliente);
            atender_scheduler(socket_cliente);
            break;
        }
        case HANDSHAKE_SCHEDULER_EVENTOS: {
            socket_scheduler_notificaciones = socket_cliente;
            log_info(logger_memory, "## Kernel Scheduler (Eventos) Conectado - FD: %d", socket_cliente);
            return NULL; 
        }
        case HANDSHAKE_CPU: {
            t_list* paquete = recibir_paquete(socket_cliente);
            char* id_cpu = (char*) list_get(paquete, 0);
            log_info(logger_memory, "## CPU %s Conectada", id_cpu);
            
            // Guardar el socket para futuros avisos
            int* socket_ptr = malloc(sizeof(int));
            *socket_ptr = socket_cliente;
            pthread_mutex_lock(&mutex_cpus);
            list_add(sockets_cpus, socket_ptr);
            pthread_mutex_unlock(&mutex_cpus);

            t_paquete* paq_resp = crear_paquete();
            paq_resp->codigo_operacion = RESPUESTA_OK;
            agregar_a_paquete(paq_resp, &segment_max_size, sizeof(int));
            enviar_paquete(paq_resp, socket_cliente);
            eliminar_paquete(paq_resp);

            // Avisar a esta nueva CPU sobre los sticks que ya existen
            pthread_mutex_lock(&mutex_sticks);
            for(int i = 0; i < list_size(sticks_conectados); i++) {
                t_mem_stick* stick = (t_mem_stick*) list_get(sticks_conectados, i);
                t_paquete* paq_aviso = crear_paquete();
                paq_aviso->codigo_operacion = NUEVO_STICK;
                agregar_a_paquete(paq_aviso, stick->ip, strlen(stick->ip) + 1);
                agregar_a_paquete(paq_aviso, stick->puerto, strlen(stick->puerto) + 1);
                agregar_a_paquete(paq_aviso, &(stick->base), sizeof(int));
                agregar_a_paquete(paq_aviso, &(stick->tamanio), sizeof(int));
                enviar_paquete(paq_aviso, socket_cliente);
                eliminar_paquete(paq_aviso);
            }
            pthread_mutex_unlock(&mutex_sticks);

            list_destroy_and_destroy_elements(paquete, free);
            atender_cpu(socket_cliente);
            break;
        }
        case CREACION_MSTICK: {
            t_list* paquete = recibir_paquete(socket_cliente);
            int size = *(int*)list_get(paquete, 0);
            char* ip_stick = (char*)list_get(paquete, 1);
            char* puerto_stick = (char*)list_get(paquete, 2);

            int base_asignada = agregar_memoria(size, socket_cliente, ip_stick, puerto_stick);

            t_paquete* paq_aviso = crear_paquete();
            paq_aviso->codigo_operacion = NUEVO_STICK;
            agregar_a_paquete(paq_aviso, ip_stick, strlen(ip_stick) + 1);
            agregar_a_paquete(paq_aviso, puerto_stick, strlen(puerto_stick) + 1);
            agregar_a_paquete(paq_aviso, &base_asignada, sizeof(int));
            agregar_a_paquete(paq_aviso, &size, sizeof(int));
            
            pthread_mutex_lock(&mutex_cpus);
            for (int i = 0; i < list_size(sockets_cpus); i++) {
                int socket_cpu = *(int*)list_get(sockets_cpus, i);
                enviar_paquete(paq_aviso, socket_cpu);
            }
            pthread_mutex_unlock(&mutex_cpus);
            eliminar_paquete(paq_aviso);

            list_destroy_and_destroy_elements(paquete, free);
            atender_stick(socket_cliente);
            break;
        }
        case HANDSHAKE_SWAP: {
            t_list* paquete = recibir_paquete(socket_cliente);
            iniciar_conexion_swap(paquete, socket_cliente);
            return NULL;
        }
        default:
            log_warning(logger_memory, "Handshake desconocido desde socket %d: %d", socket_cliente, cod_op);
            break;
    }

    close(socket_cliente);
    return NULL;
}

void atender_scheduler(int socket) {
    while (1) {
        int cod_op = recibir_operacion(socket);
        if (cod_op == -1) {
            log_warning(logger_memory, "Kernel Scheduler desconectado");
            break;
        }

        switch (cod_op) {
            case CREAR_PROCESO: {
                t_list* paquete = recibir_paquete(socket);
                op_crear_proceso(paquete, socket);
                break;
            }
            case CREAR_SEGMENTO: {
                t_list* paquete = recibir_paquete(socket);
                crear_segmento(paquete, socket);
                break;
            }
            case ELIMINAR_SEGMENTO: {
                t_list* paquete = recibir_paquete(socket);
                eliminar_segmento(paquete, socket);
                break;
            }
            case LEER_MEMORIA: {
                t_list* paquete = recibir_paquete(socket);
                op_leer_memoria(paquete, socket);
                break;
            }
            case ESCRIBIR_MEMORIA: {
                t_list* paquete = recibir_paquete(socket);
                op_escribir_memoria(paquete, socket);
                break;
            }
            case INICIAR_COMPACTACION: {
                compactar(socket);
                break;
            }
            case FINALIZAR_PROCESO: {
                t_list* paquete = recibir_paquete(socket);
                finalizar_proceso(paquete,socket);
                break;
            }
            case SUSPENDER_PROCESO: {
                t_list* paquete = recibir_paquete(socket);
                suspender_proceso(paquete,socket);
                break;
            }
            case DESSUSPENDER_PROCESO: {
                t_list* paquete = recibir_paquete(socket);
                dessuspender_proceso(paquete,socket);
                break;
            }
            default:
                log_warning(logger_memory, "Operación desconocida del Scheduler: %d", cod_op);
                break;
        }
    }
}

void atender_cpu(int socket) {
    while (1) {
        int cod_op = recibir_operacion(socket);
        if (cod_op == -1) {
            log_warning(logger_memory, "CPU desconectada");
            break;
        }

        switch (cod_op) {
            case FETCH_INSTRUCCION: {
                t_list* paquete = recibir_paquete(socket);
                op_fetch_instruccion(paquete, socket);
                break;
            }
                case PEDIR_CONTEXTO: {
                t_list* paquete = recibir_paquete(socket);
                op_enviar_contexto(paquete, socket);
                break;
            }
            case ACTUALIZAR_CONTEXTO: {
                t_list* paquete = recibir_paquete(socket);
                op_actualizar_contexto(paquete, socket);
                break;
            }
            default:
                log_warning(logger_memory, "Operación desconocida de CPU: %d", cod_op);
                break;
        }
    }
}

void atender_stick(int socket) {
    while (1) {
        int cod_op = recibir_operacion(socket);
        if (cod_op == -1) {
            bool findStick(void* mstick) {
                t_mem_stick* stick = (t_mem_stick*) mstick;
                return stick->socket == socket;
            }

            pthread_mutex_lock(&mutex_sticks);
            t_mem_stick* stick = list_remove_by_condition(sticks_conectados, findStick);
            pthread_mutex_unlock(&mutex_sticks);

            if (stick != NULL) {
                log_warning(logger_memory, "Memory Stick desconectado - memoria corrupta");
                t_paquete* paquete = crear_paquete();
                paquete->codigo_operacion = DESCONEXION_MSTICK;
                enviar_paquete_eventos_scheduler(paquete);
                eliminar_paquete(paquete);
                free(stick);
            }
            break;
        }

        log_warning(logger_memory, "Operación inesperada del Memory Stick: %d", cod_op);
    }
}

void enviar_paquete_scheduler(t_paquete* paquete) {
    pthread_mutex_lock(&mutex_socket_scheduler);
    enviar_paquete(paquete, socket_scheduler);
    pthread_mutex_unlock(&mutex_socket_scheduler);
}

void enviar_paquete_eventos_scheduler(t_paquete* paquete) {
    if (socket_scheduler_notificaciones != -1) {
        pthread_mutex_lock(&mutex_socket_notificaciones);
        enviar_paquete(paquete, socket_scheduler_notificaciones);
        pthread_mutex_unlock(&mutex_socket_notificaciones);
    } else {
        log_error(logger_memory, "No hay socket de eventos del Scheduler para enviar notificacion");
    }
}