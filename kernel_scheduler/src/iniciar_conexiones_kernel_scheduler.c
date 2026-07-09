#include "iniciar_conexiones_kernel_scheduler.h"
#include "scheduler_gestor.h"      

#include "colas_estados.h"
#include "manejo_pcb.h"
#include "corto_plazo.h"
#include "largo_plazo.h"
#include "recursos.h"
#include "mediano_plazo.h"
#include "utils.h"
#include <commons/string.h>
#include <stdlib.h>
#include <string.h>

t_dictionary* direcciones_io_pendientes = NULL;
pthread_mutex_t mutex_direcciones_io;

t_dictionary* pids_en_limbo_io = NULL;
pthread_mutex_t mutex_limbo;

void devolver_proceso_a_cpu(t_pcb* pcb, int socket_cpu) {
    t_paquete* paquete_dispatch = crear_paquete();
    paquete_dispatch->codigo_operacion = DESPACHAR_PROCESO;
    agregar_a_paquete(paquete_dispatch, &(pcb->pid), sizeof(uint32_t));
    agregar_a_paquete(paquete_dispatch, &(pcb->registros), sizeof(t_registro));
    enviar_paquete(paquete_dispatch, socket_cpu);
    eliminar_paquete(paquete_dispatch);
}

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    int identificador_cliente = recibir_operacion(socket_cliente);
    
    switch(identificador_cliente) {
        case HANDSHAKE_IO_SLEEP: 
            socket_io_sleep = socket_cliente;
            list_destroy_and_destroy_elements(recibir_paquete(socket_cliente), free);
            log_info(logger_scheduler, "Interfaz SLEEP conectada");
            
            break;
        case HANDSHAKE_IO_STDIN:
            socket_io_stdin = socket_cliente;
            list_destroy_and_destroy_elements(recibir_paquete(socket_cliente), free);
            log_info(logger_scheduler, "Interfaz STDIN conectada");
            
            break;
        case HANDSHAKE_IO_STDOUT:
            socket_io_stdout = socket_cliente;
            list_destroy_and_destroy_elements(recibir_paquete(socket_cliente), free);
            log_info(logger_scheduler, "Interfaz STDOUT conectada");
            
            break;
        case HANDSHAKE_CPU: {
            t_list* paquete = recibir_paquete(socket_cliente);
            int id_cpu = *(int*)list_get(paquete, 0);
            log_info(logger_scheduler, "## CPU %d Conectada", id_cpu);
            registrar_cpu_libre(socket_cliente);
            list_destroy_and_destroy_elements(paquete, free);
            break;
        }
        default:
            log_warning(logger_scheduler, "Handshake desconocido o CPU usando protocolo antiguo: %d", identificador_cliente);
            // Mantenemos esto por compatibilidad temporal si corren un binario viejo de CPU
            log_info(logger_scheduler, "## CPU %d Conectada", identificador_cliente);
            registrar_cpu_libre(socket_cliente);
            break;
    }

    while(1) {
        int cod_op = recibir_operacion(socket_cliente);

        if (cod_op == -1) {
            log_warning(logger_scheduler, "El cliente se ha desconectado (Socket: %d).", socket_cliente);
            break;
        }

        switch (cod_op) {
            case IO_REQUEST_SLEEP:
            case IO_REQUEST_STDIN:
            case IO_REQUEST_STDOUT: 
            case SYSCALL_SLEEP:    
            case SYSCALL_STDIN:     
            case SYSCALL_STDOUT:{
                procesar_bloqueo_io(socket_cliente, cod_op);
                break;
            }
            case IO_FINISHED: {
                t_list* paquete = recibir_paquete(socket_cliente);
                uint32_t pid_despierto;
                memcpy(&pid_despierto, list_get(paquete, 0), sizeof(uint32_t));
                log_info(logger_scheduler,"IO_FINISHED recibido para PID %d", pid_despierto);

                t_pcb* pcb_recuperado = desencolar_de_block_por_pid(pid_despierto);
                bool estaba_suspendido = false;

                if (pcb_recuperado == NULL) {
                    pcb_recuperado = desencolar_de_susp_block_por_pid(pid_despierto);
                    if (pcb_recuperado != NULL) {
                        estaba_suspendido = true;
                    }
                }

               if (pcb_recuperado == NULL) {
                    log_warning(logger_scheduler, "PID %d transicionando a SWAP (Memoria ocupada). Registrando bandera de I/O en el Limbo.", pid_despierto);
                    
                    char* key_pid = string_itoa(pid_despierto);
                    
                    pthread_mutex_lock(&mutex_limbo);
                    dictionary_put(pids_en_limbo_io, key_pid, string_duplicate("OK"));
                    pthread_mutex_unlock(&mutex_limbo);

                    if (socket_cliente == socket_io_stdin) {
                        char* texto_ingresado = (char*) list_get(paquete, 1);
                        
                        pthread_mutex_lock(&mutex_direcciones_io);
                        uint32_t* dir_fisica_ptr = (uint32_t*) dictionary_remove(direcciones_io_pendientes, key_pid);
                        pthread_mutex_unlock(&mutex_direcciones_io);
                        
                        if (dir_fisica_ptr != NULL) {
                            t_stdin_pendiente* pendiente = malloc(sizeof(t_stdin_pendiente));
                            pendiente->texto = strdup(texto_ingresado);
                            pendiente->dir_fisica = *dir_fisica_ptr;
                            free(dir_fisica_ptr);
                            
                            pthread_mutex_lock(&mutex_stdin_pendientes);
                            dictionary_put(stdin_pendientes, key_pid, pendiente);
                            pthread_mutex_unlock(&mutex_stdin_pendientes);
                        }
                    }
                    free(key_pid);
                    list_destroy_and_destroy_elements(paquete, free);
                    
                    break;
                } 

               if (pcb_recuperado != NULL) {
                    if (estaba_suspendido) {
                        t_paquete* paquete_dessusp = crear_paquete();
                        paquete_dessusp->codigo_operacion = DESSUSPENDER_PROCESO;
                        agregar_a_paquete(paquete_dessusp, &(pcb_recuperado->pid), sizeof(uint32_t));
                        
                        pthread_mutex_lock(&mutex_socket_memoria);
                        enviar_paquete(paquete_dessusp, socket_memoria);
                        int respuesta = recibir_operacion(socket_memoria);
                        t_list* paquete_vacio = recibir_paquete(socket_memoria);
                        list_destroy_and_destroy_elements(paquete_vacio, free);
                        pthread_mutex_unlock(&mutex_socket_memoria);
                        eliminar_paquete(paquete_dessusp);
                       
                        if(respuesta != RESPUESTA_OK){
                            log_warning(logger_scheduler, "No se pudo desuspender PID %d (sin memoria). Queda en SUSP_READY esperando.", pcb_recuperado->pid);
                            
                            if (socket_cliente == socket_io_stdin) {
                                char* texto_ingresado = (char*) list_get(paquete, 1);
                                char* key_pid = string_itoa(pid_despierto);
                                
                                pthread_mutex_lock(&mutex_direcciones_io);
                                uint32_t* dir_fisica_ptr = (uint32_t*) dictionary_remove(direcciones_io_pendientes, key_pid);
                                pthread_mutex_unlock(&mutex_direcciones_io);
                                
                                if (dir_fisica_ptr != NULL) {
                                    t_stdin_pendiente* pendiente = malloc(sizeof(t_stdin_pendiente));
                                    pendiente->texto = strdup(texto_ingresado);
                                    pendiente->dir_fisica = *dir_fisica_ptr;
                                    free(dir_fisica_ptr);
                                    
                                    pthread_mutex_lock(&mutex_stdin_pendientes);
                                    dictionary_put(stdin_pendientes, key_pid, pendiente);
                                    pthread_mutex_unlock(&mutex_stdin_pendientes);
                                }
                                free(key_pid);
                            }
                            
                            encolar_en_susp_ready(pcb_recuperado);
                            list_destroy_and_destroy_elements(paquete, free);
                            break; 
                        }
                        log_info(logger_scheduler, "Proceso %d desuspendido correctamente tras IO", pcb_recuperado->pid);
                    }

                    // Dessuspension exitosa o no estaba suspendido: flujo normal
                    if (socket_cliente == socket_io_stdin) {
                        char* texto_ingresado = (char*) list_get(paquete, 1);
                        char* key_pid = string_itoa(pid_despierto);
                        
                        pthread_mutex_lock(&mutex_direcciones_io);
                        uint32_t* dir_fisica_ptr = (uint32_t*) dictionary_remove(direcciones_io_pendientes, key_pid);
                        pthread_mutex_unlock(&mutex_direcciones_io);
                        
                        free(key_pid);
                        
                        if (dir_fisica_ptr == NULL) {
                            log_error(logger_scheduler, "CRÍTICO: No se encontró la dir_fisica de STDIN para PID %d", pid_despierto);
                        } else {
                            uint32_t dir_fisica = *dir_fisica_ptr; 
                            free(dir_fisica_ptr); 

                            uint32_t tamanio = strlen(texto_ingresado) + 1;

                            log_info(logger_scheduler, "Guardando entrada de STDIN en Memoria para PID: %d", pid_despierto);

                            t_paquete* peticion_escritura = crear_paquete();
                            peticion_escritura->codigo_operacion = ESCRIBIR_MEMORIA;
                            agregar_a_paquete(peticion_escritura, &pid_despierto, sizeof(uint32_t));
                            agregar_a_paquete(peticion_escritura, &dir_fisica, sizeof(uint32_t));
                            agregar_a_paquete(peticion_escritura, &tamanio, sizeof(uint32_t));
                            agregar_a_paquete(peticion_escritura, texto_ingresado, tamanio);
                            
                            pthread_mutex_lock(&mutex_socket_memoria);
                            enviar_paquete(peticion_escritura, socket_memoria);
                            int resp_escritura = recibir_operacion(socket_memoria); 
                            
                            t_list* paquete_vacio = recibir_paquete(socket_memoria);
                            list_destroy_and_destroy_elements(paquete_vacio, free);

                            if(resp_escritura == RESPUESTA_OK){
                                // Éxito
                            } else {
                                log_error(logger_scheduler, "Error escribiendo en memoria el STDIN");
                            }
                            pthread_mutex_unlock(&mutex_socket_memoria);
                            eliminar_paquete(peticion_escritura);
                        }
                    }
                    
                    t_estado estado_anterior = pcb_recuperado->estado;
                    pcb_recuperado->estado = READY;
                    log_info(logger_scheduler, "## (%d) finalizó IO y pasa de %s a READY", 
                             pcb_recuperado->pid, estado_a_string(estado_anterior));
                    
                    encolar_en_ready(pcb_recuperado);

                } else {
                    log_warning(logger_scheduler, "Llegó IO_FINISHED pero no se encontró el PID %d ni en BLOCK ni en SUSP_BLOCK.", pid_despierto);
                }
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
            case SYSCALL_MUTEX_CREATE: {
                t_list* paquete = recibir_paquete(socket_cliente);
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);
                char* recurso_pedido = string_duplicate(list_get(paquete, 2));

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_CREATE", pcb_ejecutando->pid);
                    crear_recurso(recurso_pedido);
                    devolver_proceso_a_cpu(pcb_ejecutando, socket_cliente);
                }
             
                
                free(recurso_pedido);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
        case SYSCALL_MUTEX_LOCK: {
                t_list* paquete = recibir_paquete(socket_cliente);
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);
                
                char* recurso_pedido = string_duplicate(list_get(paquete, 2));
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_LOCK", pcb_ejecutando->pid);
                    lock_recurso(recurso_pedido, socket_cliente);
                }

        
                free(recurso_pedido);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
          case SYSCALL_MUTEX_UNLOCK: {
                t_list* paquete = recibir_paquete(socket_cliente);
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                char* recurso_liberar = string_duplicate(list_get(paquete, 2));
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_UNLOCK", pcb_ejecutando->pid);
                    unlock_recurso(recurso_liberar, socket_cliente);
                }
                free(recurso_liberar);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
           case SYSCALL_MEM_ALLOC: {
                t_list* paquete = recibir_paquete(socket_cliente);
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));

                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MEM_ALLOC", pcb_ejecutando->pid);
                }
                char* id_str = (char*) list_get(paquete, 2);
                uint32_t id_segmento = (uint32_t) atoi(id_str);
                
                char* tamanio_str = (char*) list_get(paquete, 3);
                uint32_t tamanio_pedido = (uint32_t) atoi(tamanio_str);

                t_paquete* peticion_memoria = crear_paquete();
                peticion_memoria->codigo_operacion = CREAR_SEGMENTO;
                agregar_a_paquete(peticion_memoria, &(pcb_ejecutando->pid), sizeof(uint32_t));
                agregar_a_paquete(peticion_memoria, &id_segmento, sizeof(uint32_t));
                agregar_a_paquete(peticion_memoria, &tamanio_pedido, sizeof(uint32_t));
                
                pthread_mutex_lock(&mutex_socket_memoria);
                enviar_paquete(peticion_memoria, socket_memoria);
                int respuesta_memoria = recibir_operacion(socket_memoria);
                t_list* paquete_vacio = recibir_paquete(socket_memoria);
                list_destroy_and_destroy_elements(paquete_vacio, free);
                pthread_mutex_unlock(&mutex_socket_memoria);
                eliminar_paquete(peticion_memoria);

                if (respuesta_memoria == RESPUESTA_OK) {
                    devolver_proceso_a_cpu(pcb_ejecutando, socket_cliente);
                } else if (respuesta_memoria == COMPACTACION_NECESARIA) {
                    log_warning(logger_scheduler, "Memoria fragmentada. Iniciando protocolo de compactación.");
                    activar_pausa_compactacion();
                    interrumpir_cpus_por_compactacion(socket_cliente);

                    bool cpus_vacias = false;
                    while(!cpus_vacias){
                        pthread_mutex_lock(&mutex_cpus_ocupadas);
                        if (dictionary_size(cpus_ocupadas) <= 1) {
                            cpus_vacias = true;
                        }
                        pthread_mutex_unlock(&mutex_cpus_ocupadas);
                        
                        if (!cpus_vacias) {
                            usleep(10000); 
                        }
                    }
                    log_info(logger_scheduler, "Todas las CPUs desalojadas. Ordenando INICIAR_COMPACTACION a Memoria.");
                   
                    t_paquete* orden_compactar = crear_paquete();
                    orden_compactar->codigo_operacion = INICIAR_COMPACTACION;
                    pthread_mutex_lock(&mutex_socket_memoria);
                    enviar_paquete(orden_compactar, socket_memoria);
                    int conf_compactacion = recibir_operacion(socket_memoria);
                    t_list* paquete_vacio2 = recibir_paquete(socket_memoria);
                    list_destroy_and_destroy_elements(paquete_vacio2, free);
                    pthread_mutex_unlock(&mutex_socket_memoria);
                    
                    eliminar_paquete(orden_compactar);
                    desactivar_pausa_compactacion();

                    if (conf_compactacion == COMPACTACION_OK || conf_compactacion == RESPUESTA_OK) {
                        
                        log_info(logger_scheduler, "Compactación exitosa. Reintentando MEM_ALLOC para PID %d", pcb_ejecutando->pid);
                        t_paquete* peticion_retry = crear_paquete();
                        peticion_retry->codigo_operacion = CREAR_SEGMENTO;
                        agregar_a_paquete(peticion_retry, &(pcb_ejecutando->pid), sizeof(uint32_t));
                        agregar_a_paquete(peticion_retry, &id_segmento, sizeof(uint32_t));
                        agregar_a_paquete(peticion_retry, &tamanio_pedido, sizeof(uint32_t));
                        
                        pthread_mutex_lock(&mutex_socket_memoria);
                        enviar_paquete(peticion_retry, socket_memoria);
                        
                        int resp_retry = recibir_operacion(socket_memoria);
                        t_list* basurita = recibir_paquete(socket_memoria);
                        list_destroy_and_destroy_elements(basurita, free);
                        
                        pthread_mutex_unlock(&mutex_socket_memoria);
                        eliminar_paquete(peticion_retry);
            
                        if (resp_retry == RESPUESTA_OK) {
                            devolver_proceso_a_cpu(pcb_ejecutando, socket_cliente);
                        } else {
                            log_error(logger_scheduler, "Incluso tras compactar no hay memoria para PID %d.", pcb_ejecutando->pid);
                            procesar_fin_proceso(socket_cliente, "OUT_OF_MEMORY");
                        }
                    } else {
                        log_error(logger_scheduler, "Fallo crítico en la compactación. Abortando proceso.");
                        procesar_fin_proceso(socket_cliente, "OUT_OF_MEMORY");
                    }
                } else {
                    log_error(logger_scheduler, "Out Of Memory para PID %d. Murió.", pcb_ejecutando->pid);
                    procesar_fin_proceso(socket_cliente, "OUT_OF_MEMORY");
                }
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }

            case SYSCALL_MEM_FREE: {
                t_list* paquete = recibir_paquete(socket_cliente);
                
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);
                
                char* id_str = (char*) list_get(paquete, 2);
                int id_segmento = atoi(id_str);

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MEM_FREE", pcb_ejecutando->pid);
                
                    t_paquete* paquete_km = crear_paquete();
                    paquete_km->codigo_operacion = ELIMINAR_SEGMENTO;
                    
                    agregar_a_paquete(paquete_km, &(pcb_ejecutando->pid), sizeof(pcb_ejecutando->pid)); 
                    agregar_a_paquete(paquete_km, &id_segmento, sizeof(int));
                    
                    pthread_mutex_lock(&mutex_socket_memoria);

                    enviar_paquete(paquete_km, socket_memoria);
                    eliminar_paquete(paquete_km);

                    // esperar confirmación de la memoria 
                    int respuesta_km = recibir_operacion(socket_memoria);
                    t_list* paquete_vacio = recibir_paquete(socket_memoria);
                    list_destroy_and_destroy_elements(paquete_vacio, free);
                    pthread_mutex_unlock(&mutex_socket_memoria);

                    if (respuesta_km == RESPUESTA_OK) {
                        log_info(logger_scheduler, "Memoria liberada por MEM_FREE. Despertando Mediano Plazo...");
                        revisar_y_des_suspender_procesos();
                    } else {
                        log_error(logger_scheduler, "Error desde Kernel Memory al intentar hacer MEM_FREE");
                    }
                    
                    //  devolver a la CPU (tiene que ser la misma CPU, usando socket_cliente)
                   devolver_proceso_a_cpu(pcb_ejecutando, socket_cliente);
                }
                
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }

            case SYSCALL_INIT_PROC: {
                t_list* paquete = recibir_paquete(socket_cliente);
                t_registro registros_cpu;
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                if (pcb_ejecutando) pcb_ejecutando->registros = registros_cpu;
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);
                
                char* path_script = string_duplicate(list_get(paquete, 2));
                char* prioridad_str = (char*) list_get(paquete, 3);
                uint32_t prioridad = (uint32_t) atoi(prioridad_str);

                if (prioridad >= cantidad_niveles_prioridad) {
                    uint32_t prioridad_maxima = cantidad_niveles_prioridad > 0 ? cantidad_niveles_prioridad - 1 : 0;
                    log_warning(logger_scheduler, "PID %d solicitó prioridad %d fuera de rango. Forzando a prioridad %d.", 
                                pcb_ejecutando ? pcb_ejecutando->pid : -1, prioridad, prioridad_maxima);
                    prioridad = prioridad_maxima;
                }

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: INIT_PROC", pcb_ejecutando->pid);
                    inicializar_proceso_inicial(path_script, prioridad);
                    devolver_proceso_a_cpu(pcb_ejecutando, socket_cliente);
                }
                
                free(path_script);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
            case SYSCALL_EXIT: { 
                t_list* paquete_cpu = recibir_paquete(socket_cliente);
                log_info(logger_scheduler, "La CPU solicita finalizar un proceso.");
                procesar_fin_proceso(socket_cliente, "SUCCESS");
                list_destroy_and_destroy_elements(paquete_cpu, free);
                break;
            }
            case PROCESO_SEG_FAULT: {
                t_list* paquete_cpu = recibir_paquete(socket_cliente);
                log_info(logger_scheduler, "La CPU reportó un error de memoria.");
                procesar_fin_proceso(socket_cliente, "SEG_FAULT");
                list_destroy_and_destroy_elements(paquete_cpu, free);
                break;
            }
            case INTERRUPCION_QUANTUM:
            case INTERRUPCION_DESALOJO:
            case INTERRUPCION_COMPACTACION: {
                t_list* paquete_cpu = recibir_paquete(socket_cliente);
                t_pcb* pcb_desalojado = obtener_pcb_por_socket(socket_cliente);
    
                if(pcb_desalojado != NULL) {
                    t_registro registros_cpu;
                    memcpy(&registros_cpu, list_get(paquete_cpu, 1), sizeof(t_registro));
                    pcb_desalojado->registros = registros_cpu;

                    if (cod_op == INTERRUPCION_COMPACTACION) {

                        encolar_al_principio_ready(pcb_desalojado);
                    } 
                    else {
                        if (cod_op == INTERRUPCION_QUANTUM) {
                            log_info(logger_scheduler, "## (%d) - Desalojado por fin de quantum", pcb_desalojado->pid);
                        }
                        encolar_en_ready(pcb_desalojado);
                    }
                }          
                registrar_cpu_libre(socket_cliente);
                list_destroy_and_destroy_elements(paquete_cpu, free);
                break;
            }
            default:
                log_error(logger_scheduler, "Operación desconocida: %d", cod_op);
                break;
        }
    }

    log_info(logger_scheduler, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}


void inicializar_gestor(char* path_config)
 {

    config_scheduler = config_create(path_config);
    if (config_scheduler == NULL) {
        log_error(logger_scheduler, "Error Fatal: No se encontró el archivo config de scheduler.");
        exit(EXIT_FAILURE); 
    }

    puerto_escucha          = config_get_string_value(config_scheduler, "PUERTO_ESCUCHA");
    ip_memoria              = config_get_string_value(config_scheduler, "IP_MEMORIA");
    puerto_memoria          = config_get_string_value(config_scheduler, "PUERTO_MEMORIA");
    planification_algorithm = config_get_string_value(config_scheduler, "PLANIFICATION_ALGORITHM");
    quantum                 = config_get_int_value(config_scheduler, "QUANTUM");
    log_level               = config_get_string_value(config_scheduler,"LOG_LEVEL");
    queues_algorithms       = config_get_array_value(config_scheduler, "QUEUES_ALGORITHMS");    
    rr_quantum              = config_get_int_value(config_scheduler, "RR_QUANTUM");
    queue_preemption        = config_get_string_value(config_scheduler, "QUEUE_PREEMPTION");   
    suspension_timeout      = config_get_int_value(config_scheduler, "SUSPENSION_TIMEOUT");

    log_info(logger_scheduler, "Configuración cargada correctamente.");
    log_info(logger_scheduler, "Algoritmo: %s | Quantum: %d", planification_algorithm, quantum);

    direcciones_io_pendientes = dictionary_create();
    pthread_mutex_init(&mutex_direcciones_io, NULL);

    stdin_pendientes = dictionary_create();
    pthread_mutex_init(&mutex_stdin_pendientes, NULL);

    pids_en_limbo_io = dictionary_create();
    pthread_mutex_init(&mutex_limbo, NULL);
}


void* escuchar_eventos_memoria(void* arg) {
    int socket = *(int*)arg;
    log_info(logger_scheduler, "Hilo de eventos de Memoria iniciado en socket %d", socket);

    while(1) {
        int cod_op = recibir_operacion(socket);

        if(cod_op == -1) {
            log_error(logger_scheduler, "Se perdió la conexión del canal de eventos con Kernel Memory.");
            exit(EXIT_FAILURE);
        }

        switch(cod_op) {
            case NOTIFICACION_MEMORIA:
                t_list* paquete = recibir_paquete(socket);
                int tamanio = *(int*) list_get(paquete,0);
                log_info(logger_scheduler, "Notificación asíncrona recibida: La memoria principal ha cambiado su tamaño en %d",tamanio);
                revisar_y_des_suspender_procesos();
                list_destroy_and_destroy_elements(paquete, free);
                break;

            case DESCONEXION_MSTICK:
                t_list* paquete_bsod = recibir_paquete(socket);
                list_destroy_and_destroy_elements(paquete_bsod, free);
                log_error(logger_scheduler, "¡BLUE SCREEN OF DEATH! Kernel Memory reporta Memory Stick desconectado.");
                log_error(logger_scheduler, "Finalizando TODOS los procesos activos por BSOD...");
                destruir_colas();

                pthread_mutex_lock(&mutex_cpus_ocupadas);
                dictionary_destroy_and_destroy_elements(cpus_ocupadas, (void*)destruir_pcb);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                pthread_mutex_destroy(&mutex_cpus_ocupadas);
                liberar_gestor_recursos();
                config_destroy(config_scheduler);
                log_error(logger_scheduler, "La memoria se encuentra corrupta. Apagando el sistema por seguridad...");
                log_destroy(logger_scheduler);
                
                exit(EXIT_FAILURE);
                break;

            default:
                log_warning(logger_scheduler, "Evento desconocido desde Kernel Memory: %d", cod_op);
                break;
        }
    }
    return NULL;
}


void procesar_bloqueo_io(int socket_cpu, op_code motivo_io) {
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    uint32_t pid;
    memcpy(&pid, list_get(paquete_cpu, 0), sizeof(uint32_t));

    t_registro registros_cpu;
    memcpy(&registros_cpu, list_get(paquete_cpu, 1), sizeof(t_registro));
    t_pcb* pcb_bloqueado = obtener_pcb_por_socket(socket_cpu);

    if(pcb_bloqueado != NULL && pcb_bloqueado->pid == pid) {

        pcb_bloqueado->registros = registros_cpu;

        char* nombre_syscall = "";
        if (motivo_io == IO_REQUEST_SLEEP || motivo_io == SYSCALL_SLEEP) nombre_syscall = "SLEEP";
        else if (motivo_io == IO_REQUEST_STDIN || motivo_io == SYSCALL_STDIN) nombre_syscall = "STDIN";
        else if (motivo_io == IO_REQUEST_STDOUT || motivo_io == SYSCALL_STDOUT) nombre_syscall = "STDOUT";
        
        log_info(logger_scheduler, "## (%d) - Solicitó syscall: %s", pid, nombre_syscall);

        t_estado estado_anterior = pcb_bloqueado->estado;
        pcb_bloqueado->estado = BLOCK;
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado BLOCK",
        pcb_bloqueado->pid, estado_a_string(estado_anterior));

        t_paquete* paquete_io = crear_paquete();
        
        if (motivo_io == IO_REQUEST_SLEEP || motivo_io == SYSCALL_SLEEP) {
            paquete_io->codigo_operacion = IO_REQUEST_SLEEP;
        } else if (motivo_io == IO_REQUEST_STDIN || motivo_io == SYSCALL_STDIN) {
            paquete_io->codigo_operacion = IO_REQUEST_STDIN;
        } else if (motivo_io == IO_REQUEST_STDOUT || motivo_io == SYSCALL_STDOUT) {
            paquete_io->codigo_operacion = IO_REQUEST_STDOUT;
        }


        agregar_a_paquete(paquete_io, &pid, sizeof(uint32_t));

        int socket_destino = -1;

        if (motivo_io == IO_REQUEST_SLEEP || motivo_io == SYSCALL_SLEEP) {
            encolar_en_block_sleep(pcb_bloqueado);
            char* parametro_str = (char*) list_get(paquete_cpu, 2);
            uint32_t tiempo = (uint32_t) atoi(parametro_str);
            agregar_a_paquete(paquete_io, &tiempo, sizeof(uint32_t));
            socket_destino = socket_io_sleep;
        }
        else if (motivo_io == IO_REQUEST_STDIN || motivo_io == SYSCALL_STDIN) {
            encolar_en_block_stdin(pcb_bloqueado);
            
            char* dir_fisica_str = (char*) list_get(paquete_cpu, 2);
            char* tamanio_str = (char*) list_get(paquete_cpu, 3);
            
            uint32_t dir_fisica = (uint32_t) atoi(dir_fisica_str);
            uint32_t tamanio = (uint32_t) atoi(tamanio_str);
            
            agregar_a_paquete(paquete_io, &tamanio, sizeof(uint32_t));
            socket_destino = socket_io_stdin;
            
            uint32_t* dir_fisica_ptr = malloc(sizeof(uint32_t));
            *dir_fisica_ptr = dir_fisica;
            
            char* key_pid = string_itoa(pid);
            
            pthread_mutex_lock(&mutex_direcciones_io);
            dictionary_put(direcciones_io_pendientes, key_pid, dir_fisica_ptr);
            pthread_mutex_unlock(&mutex_direcciones_io);
            
            free(key_pid);
        }
        else if (motivo_io == IO_REQUEST_STDOUT || motivo_io == SYSCALL_STDOUT) {
            encolar_en_block_stdout(pcb_bloqueado);
           
            char* dir_fisica_str = (char*) list_get(paquete_cpu, 2); 
            char* tamanio_str = (char*) list_get(paquete_cpu, 3);
            uint32_t dir_fisica = (uint32_t) atoi(dir_fisica_str);
            uint32_t tamanio = (uint32_t) atoi(tamanio_str);

            t_paquete* peticion_lectura = crear_paquete();
            peticion_lectura->codigo_operacion = LEER_MEMORIA;
            agregar_a_paquete(peticion_lectura, &pid, sizeof(uint32_t));
            agregar_a_paquete(peticion_lectura, &dir_fisica, sizeof(uint32_t));
            agregar_a_paquete(peticion_lectura, &tamanio, sizeof(uint32_t));

            pthread_mutex_lock(&mutex_socket_memoria);
            enviar_paquete(peticion_lectura, socket_memoria);

            int respuesta_memoria_op = recibir_operacion(socket_memoria);

            t_list* respuesta_paquete = recibir_paquete(socket_memoria);
            pthread_mutex_unlock(&mutex_socket_memoria);
            eliminar_paquete(peticion_lectura);

            if (respuesta_memoria_op == RESPUESTA_OK) { 
                char* contenido_real = string_duplicate(list_get(respuesta_paquete, 0));
                agregar_a_paquete(paquete_io, contenido_real, strlen(contenido_real) + 1);
                socket_destino = socket_io_stdout;
                free(contenido_real);
            } 
            else if (respuesta_memoria_op == PROCESO_SEG_FAULT) {
                log_error(logger_scheduler, "Error de Memoria al leer STDOUT para PID %d. Segmentation Fault.", pid);     
   
                t_pcb* pcb_a_eliminar = desencolar_de_block_por_pid(pid);
                if (pcb_a_eliminar != NULL) {
                    t_paquete* paquete_fin = crear_paquete();
                    paquete_fin->codigo_operacion = FINALIZAR_PROCESO;
                    agregar_a_paquete(paquete_fin, &(pcb_a_eliminar->pid), sizeof(uint32_t));

                    pthread_mutex_lock(&mutex_socket_memoria);
                    enviar_paquete(paquete_fin, socket_memoria);
                    eliminar_paquete(paquete_fin);
                    recibir_operacion(socket_memoria); 
                    t_list* paquete_vacio = recibir_paquete(socket_memoria);
                    list_destroy_and_destroy_elements(paquete_vacio, free);
                    pthread_mutex_unlock(&mutex_socket_memoria);

                    t_estado estado_anterior = pcb_a_eliminar->estado;
                    pcb_a_eliminar->estado = EXIT;
                    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pcb_a_eliminar->pid, estado_a_string(estado_anterior));
                    log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de SEG_FAULT", pcb_a_eliminar->pid);

                    liberar_mutex_retenidos_por_pid(pcb_a_eliminar->pid);
                    destruir_pcb(pcb_a_eliminar);

                    revisar_y_des_suspender_procesos();
                }
                socket_destino = -1;
            } 
            else {
                log_error(logger_scheduler, "Respuesta inesperada de Kernel Memory en STDOUT: %d", respuesta_memoria_op);
            }
            list_destroy_and_destroy_elements(respuesta_paquete, free);
        }
        
        if (socket_destino != -1) {
            enviar_paquete(paquete_io, socket_destino);
            t_args_suspension* args_susp = malloc(sizeof(t_args_suspension));
            args_susp->pid_a_vigilar = pid;
            pthread_t hilo_susp;
            pthread_create(&hilo_susp, NULL, cronometro_suspension, args_susp);
            pthread_detach(hilo_susp);
        } 
        else {
            log_error(logger_scheduler, "Error crítico: Interfaz requerida no conectada por red.");
        }
        eliminar_paquete(paquete_io);
    }
    registrar_cpu_libre(socket_cpu);
    list_destroy_and_destroy_elements(paquete_cpu, free);
}

void procesar_fin_proceso(int socket_cpu, char* motivo) {
    t_pcb* pcb_terminado = obtener_pcb_por_socket(socket_cpu);

    if(pcb_terminado != NULL) {
        t_paquete* paquete_fin = crear_paquete();
        paquete_fin -> codigo_operacion = FINALIZAR_PROCESO;
        agregar_a_paquete(paquete_fin, &(pcb_terminado->pid), sizeof(uint32_t));

        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(paquete_fin,socket_memoria);
        eliminar_paquete(paquete_fin);
        recibir_operacion(socket_memoria); 
        t_list* paquete_vacio = recibir_paquete(socket_memoria);
        list_destroy_and_destroy_elements(paquete_vacio, free);
        pthread_mutex_unlock(&mutex_socket_memoria);

        t_estado estado_anterior = pcb_terminado->estado;
        pcb_terminado->estado = EXIT;
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pcb_terminado->pid, estado_a_string(estado_anterior));
        log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de %s", pcb_terminado->pid, motivo);
        
        liberar_mutex_retenidos_por_pid(pcb_terminado->pid);
        destruir_pcb(pcb_terminado);
    }
    // cpu queda libre, se avisa al corto plazo
    registrar_cpu_libre(socket_cpu);
    revisar_y_des_suspender_procesos();
}

void interrumpir_cpus_por_compactacion(int socket_cpu_excluida) {
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    
    if (dictionary_is_empty(cpus_ocupadas)) {
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        return;
    }

    t_list* claves = dictionary_keys(cpus_ocupadas);  
    log_info(logger_scheduler, "Iniciando freno masivo de CPUs por compactación...");

    for (int i = 0; i < list_size(claves); i++) {
        char* key = list_get(claves, i);
        int socket_cpu_actual = atoi(key);

        // la cpu que pidio memoria ya esta bloqueada porque no habia
        if (socket_cpu_actual != socket_cpu_excluida) {
            t_pcb* pcb_actual = (t_pcb*) dictionary_get(cpus_ocupadas, key);
            
            if (pcb_actual != NULL) {
                t_paquete* interrupcion = crear_paquete();
                interrupcion->codigo_operacion = INTERRUPCION_COMPACTACION;
                
                // LE ADJUNTAMOS EL PID AL PAQUETE
                agregar_a_paquete(interrupcion, &(pcb_actual->pid), sizeof(uint32_t));
                
                enviar_paquete(interrupcion, socket_cpu_actual);
                eliminar_paquete(interrupcion);
                log_info(logger_scheduler, "Enviada señal de desalojo por compactación a CPU socket: %d para PID %d", socket_cpu_actual, pcb_actual->pid);
            }
        }
    }
    list_destroy(claves);
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
}