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

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    int identificador_cliente = recibir_operacion(socket_cliente);
    
    switch(identificador_cliente) {
        case HANDSHAKE_IO_SLEEP: 
            socket_io_sleep = socket_cliente;
            list_destroy(recibir_paquete(socket_cliente));
            log_info(logger_scheduler, "Interfaz SLEEP conectada");
            
            break;
        case HANDSHAKE_IO_STDIN:
            socket_io_stdin = socket_cliente;
            list_destroy(recibir_paquete(socket_cliente));
            log_info(logger_scheduler, "Interfaz STDIN conectada");
            
            break;
        case HANDSHAKE_IO_STDOUT:
            socket_io_stdout = socket_cliente;
            list_destroy(recibir_paquete(socket_cliente));
            log_info(logger_scheduler, "Interfaz STDOUT conectada");
            
            break;
        default:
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

                t_pcb* pcb_recuperado = desencolar_de_block_por_pid(pid_despierto);

                if (pcb_recuperado != NULL) {
                    t_estado estado_anterior = pcb_recuperado->estado;
                    pcb_recuperado->estado = READY;
                    log_info(logger_scheduler, "## (%d) finalizó IO y pasa de %s a READY", 
                             pcb_recuperado->pid, estado_a_string(estado_anterior));
                    
                    encolar_en_ready(pcb_recuperado);

                } else {
                    pcb_recuperado = desencolar_de_susp_block_por_pid(pid_despierto);

                    if (pcb_recuperado != NULL) {
                        t_estado estado_anterior = pcb_recuperado->estado;
                        pcb_recuperado->estado = SUSP_READY;
                        log_info(logger_scheduler, "## (%d) finalizó IO y pasa de %s a SUSP_READY", 
                                 pcb_recuperado->pid, estado_a_string(estado_anterior));
                        encolar_en_susp_ready(pcb_recuperado);
                    } else {
                        log_warning(logger_scheduler, "Llegó IO_FINISHED pero no se encontró el PID %d ni en BLOCK ni en SUSP_BLOCK.", pid_despierto);
                    }
                }
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
            case SYSCALL_MUTEX_CREATE: {
                t_list* paquete = recibir_paquete(socket_cliente);
                char* recurso_pedido = string_duplicate(list_get(paquete, 0));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_CREATE", pcb_ejecutando->pid);
                }
                crear_recurso(recurso_pedido);
                
                free(recurso_pedido);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
        case SYSCALL_MUTEX_LOCK: {
                t_list* paquete = recibir_paquete(socket_cliente);
                char* recurso_pedido = string_duplicate(list_get(paquete, 0));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_LOCK", pcb_ejecutando->pid);
                }

                lock_recurso(recurso_pedido, socket_cliente);
                free(recurso_pedido);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
          case SYSCALL_MUTEX_UNLOCK: {
                t_list* paquete = recibir_paquete(socket_cliente);
                char* recurso_liberar = string_duplicate(list_get(paquete, 0));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MUTEX_UNLOCK", pcb_ejecutando->pid);
                }

                unlock_recurso(recurso_liberar, socket_cliente);
                free(recurso_liberar);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
           case SYSCALL_MEM_ALLOC: {
                t_list* paquete = recibir_paquete(socket_cliente);
                
                // buscamos que proceso está en esta CPU para hacer el log
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                // log obligatorio
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MEM_ALLOC", pcb_ejecutando->pid);
                }
                
                t_paquete* ok = crear_paquete();
                ok->codigo_operacion = RESPUESTA_OK;
                enviar_paquete(ok, socket_cliente);
                eliminar_paquete(ok);
                
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }

            case SYSCALL_MEM_FREE: {
                t_list* paquete = recibir_paquete(socket_cliente);
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                // log obligatorio
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: MEM_FREE", pcb_ejecutando->pid);
                }
                
                t_paquete* ok = crear_paquete();
                ok->codigo_operacion = RESPUESTA_OK;
                enviar_paquete(ok, socket_cliente);
                eliminar_paquete(ok);
                
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }

            case SYSCALL_INIT_PROC: {
                t_list* paquete = recibir_paquete(socket_cliente);
                char* path_script = string_duplicate(list_get(paquete, 0));
                
                char* key = string_itoa(socket_cliente);
                pthread_mutex_lock(&mutex_cpus_ocupadas);
                t_pcb* pcb_ejecutando = (t_pcb*) dictionary_get(cpus_ocupadas, key);
                pthread_mutex_unlock(&mutex_cpus_ocupadas);
                free(key);

                // Log Obligatorio
                if(pcb_ejecutando != NULL) {
                    log_info(logger_scheduler, "## (%d) - Solicitó syscall: INIT_PROC", pcb_ejecutando->pid);
                }
                
                // la función inicializar_proceso_inicial hace el log obligatorio
                inicializar_proceso_inicial(path_script);
                
                t_paquete* ok = crear_paquete();
                ok->codigo_operacion = RESPUESTA_OK;
                enviar_paquete(ok, socket_cliente);
                eliminar_paquete(ok);
                
                free(path_script);
                list_destroy_and_destroy_elements(paquete, free);
                break;
            }
            case SYSCALL_EXIT:
                log_info(logger_scheduler, "La CPU solicita finalizar un proceso.");
                procesar_fin_proceso(socket_cliente);
                break;
            case PROCESO_DESALOJADO: {
                t_list* paquete_cpu = recibir_paquete(socket_cliente);
                t_pcb* pcb_desalojado = obtener_pcb_por_socket(socket_cliente);
    
                if(pcb_desalojado != NULL) {
                    log_info(logger_scheduler, "## (%d) - Desalojado por fin de quantum", pcb_desalojado->pid);
        
                    // GUARDADO DE CONTEXTO (como hicimos en el IO)
                    t_registro registros_cpu;
                    memcpy(&registros_cpu, list_get(paquete_cpu, 1), sizeof(t_registro));
                    pcb_desalojado->registros = registros_cpu;
        
                    encolar_en_ready(pcb_desalojado); 
                }
                registrar_cpu_libre(socket_cliente);
                list_destroy_and_destroy_elements(paquete_cpu, free);
                break;
            }
            default:
                log_error(logger_scheduler, "Operación desconocida o no manejada aún: %d", cod_op);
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
            char* registro_tam_str = (char*) list_get(paquete_cpu, 3);
            uint32_t tamanio = (uint32_t) atoi(registro_tam_str);
            agregar_a_paquete(paquete_io, &tamanio, sizeof(uint32_t));
            socket_destino = socket_io_stdin;
        }
        else if (motivo_io == IO_REQUEST_STDOUT || motivo_io == SYSCALL_STDOUT) {
            encolar_en_block_stdout(pcb_bloqueado);
            char* contenido_mock = "Texto simulado para STDOUT";
            agregar_a_paquete(paquete_io, contenido_mock, strlen(contenido_mock) + 1);
            socket_destino = socket_io_stdout;
        }
        
        if (socket_destino != -1) {
            enviar_paquete(paquete_io, socket_destino);
            eliminar_paquete(paquete_io);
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

void procesar_fin_proceso(int socket_cpu) {
    t_list* paquete_cpu = recibir_paquete(socket_cpu);
    t_pcb* pcb_terminado = obtener_pcb_por_socket(socket_cpu);

    if(pcb_terminado != NULL) {
        t_paquete* paquete_fin = crear_paquete();
        paquete_fin -> codigo_operacion = FINALIZAR_PROCESO;
        agregar_a_paquete(paquete_fin, &(pcb_terminado->pid), sizeof(uint32_t));

        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(paquete_fin,socket_memoria);
        eliminar_paquete(paquete_fin);

        int respuesta_memoria = recibir_operacion(socket_memoria);
        pthread_mutex_unlock(&mutex_socket_memoria);
        
        if (respuesta_memoria != RESPUESTA_OK) {
            log_warning(logger_scheduler, "Kernel Memory reportó un inconveniente al liberar PID %d", pcb_terminado->pid);
        }
        
        t_estado estado_anterior = pcb_terminado->estado;
        pcb_terminado->estado = EXIT;
         log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pcb_terminado->pid, estado_a_string(estado_anterior));
        log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de SUCCESS", pcb_terminado->pid);
        
        destruir_pcb(pcb_terminado);
    }

    // cpu queda libre, se avisa al corto plazo
    registrar_cpu_libre(socket_cpu);

    revisar_y_des_suspender_procesos();

    list_destroy_and_destroy_elements(paquete_cpu, free);
}