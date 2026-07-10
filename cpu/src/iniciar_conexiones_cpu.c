#include "iniciar_conexiones_cpu.h"
#include "cpu_gestor.h"
#include "utils.h"
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "operaciones_cpu.h"


void* listen_scheduler(void* socket_kernel)
{
    int socket = *(int*)socket_kernel;
    free(socket_kernel);
    while (1)
    {
        int operacion = recibir_operacion(socket);

        if (operacion == -1)
        {
            log_error(logger_cpu, "El Kernel se desconectó, cerrando cpu");
            exit(EXIT_FAILURE);
        }
        switch (operacion)
        {
            case DESPACHAR_PROCESO:
            {
                t_list* paquete = recibir_paquete(socket);
                pid_a_ejecutar = *(int*)list_get(paquete, 0);
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));

                t_paquete* msg_context = crear_paquete();
                msg_context->codigo_operacion=PEDIR_CONTEXTO;
                agregar_a_paquete(msg_context,&pid_a_ejecutar,sizeof(int));
                enviar_paquete(msg_context,socket_memoria);
                eliminar_paquete(msg_context);
                if (tabla_segmentos != NULL)
                    list_clean_and_destroy_elements(tabla_segmentos, free);
                else
                    tabla_segmentos = list_create();
                sem_wait(&sem_respuesta_contexto);
                list_destroy_and_destroy_elements(paquete, free);
                sem_post(&hay_trabajo);
            }
            break;

            case INTERRUPCION_QUANTUM:
            {   
                t_list* paquete = recibir_paquete(socket);
                uint32_t pid_interrumpido;
                memcpy(&pid_interrumpido, list_get(paquete, 0), sizeof(uint32_t));
                list_destroy_and_destroy_elements(paquete, free);

                pthread_mutex_lock(&mutex_interrupcion);
                if (pid_a_ejecutar == pid_interrumpido) {
                    log_info(logger_cpu, "## Interrupción recibida por Fin de Quantum para PID %d", pid_interrumpido);
                    hay_interrupcion = 1;
                    motivo_interrupcion = INTERRUPCION_QUANTUM;
                } else {
                    log_warning(logger_cpu, "Interrupción fantasma (Quantum) descartada. Era para PID %d pero ejecutamos PID %d", pid_interrumpido, pid_a_ejecutar);
                }
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            case INTERRUPCION_DESALOJO:
            {    
                t_list* paquete = recibir_paquete(socket);
                uint32_t pid_interrumpido;
                memcpy(&pid_interrumpido, list_get(paquete, 0), sizeof(uint32_t));
                list_destroy_and_destroy_elements(paquete, free);
                
                pthread_mutex_lock(&mutex_interrupcion);
                if (pid_a_ejecutar == pid_interrumpido) {
                    log_info(logger_cpu, "## Interrupción recibida por Desalojo para PID %d", pid_interrumpido);
                    hay_interrupcion = 1;
                    motivo_interrupcion = INTERRUPCION_DESALOJO;
                } else {
                    log_warning(logger_cpu, "Interrupción fantasma (Desalojo) descartada. Era para PID %d pero ejecutamos PID %d", pid_interrumpido, pid_a_ejecutar);
                }
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            case INTERRUPCION_COMPACTACION:
            {
                t_list* paquete = recibir_paquete(socket);
                uint32_t pid_interrumpido;
                memcpy(&pid_interrumpido, list_get(paquete, 0), sizeof(uint32_t));
                list_destroy_and_destroy_elements(paquete, free);
                
                pthread_mutex_lock(&mutex_interrupcion);
                if (pid_a_ejecutar == pid_interrumpido) {
                    log_info(logger_cpu, "## Interrupción recibida por Compactación para PID %d", pid_interrumpido);
                    hay_interrupcion = 1;
                    motivo_interrupcion = INTERRUPCION_COMPACTACION;
                } else {
                    log_warning(logger_cpu, "Interrupción fantasma (Compactación) descartada. Era para PID %d pero ejecutamos PID %d", pid_interrumpido, pid_a_ejecutar);
                }
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            default: {
                log_error(logger_cpu, "Operación desconocida");
                t_list* paquete_desconocido = recibir_paquete(socket);
                list_destroy_and_destroy_elements(paquete_desconocido, free);
                break;
            }
        }
    }
}
void inicializar_gestor(char* path_config) {
    config_cpu = config_create(path_config);
    if (config_cpu == NULL) {
        log_error(logger_cpu, "No se encontró el archivo de configuración.");
        exit(EXIT_FAILURE); 
    }

    ip_memoria          = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria      = config_get_string_value(config_cpu, "PUERTO_MEMORIA");
    ip_scheduler        = config_get_string_value(config_cpu, "IP_SCHEDULER");
    puerto_scheduler    = config_get_string_value(config_cpu, "PUERTO_SCHEDULER");
    log_level           = config_get_string_value(config_cpu, "LOG_LEVEL");
    
    log_info(logger_cpu, "Configuración cargada correctamente.");
}

void* listen_memoria(void* arg) {
    int socket = *(int*)arg;
    while (1) {
        int operacion = recibir_operacion(socket);
        if (operacion == -1) {
            log_error(logger_cpu, "El Kernel Memory se desconectó");
            exit(EXIT_FAILURE);
        }

        switch (operacion) {
            case RESPUESTA_INSTRUCCION: {
                t_list* respuesta = recibir_paquete(socket);
                instruccion_recibida = strdup((char*)list_get(respuesta, 0));
                list_destroy_and_destroy_elements(respuesta, free);
                sem_post(&sem_respuesta_instruccion);
                break;
            }

            case RESPUESTA_CONTEXTO: {
                t_list* contexto = recibir_paquete(socket);
                int cant_segmentos = *(int*)list_get(contexto, 0);
                
                for (int i = 0; i < cant_segmentos; i++) {
                    t_segmento* seg = malloc(sizeof(t_segmento));
                    memcpy(seg, list_get(contexto, i + 1), sizeof(t_segmento));
                    list_add(tabla_segmentos, seg);
                }

                list_destroy_and_destroy_elements(contexto, free);
                sem_post(&sem_respuesta_contexto);
                break;
            }

            case NUEVO_STICK: {
                t_list* datos = recibir_paquete(socket);
                char* ip = list_get(datos, 0);
                char* puerto = list_get(datos, 1);
                int base = *(int*)list_get(datos, 2);
                int tamanio = *(int*)list_get(datos, 3);

                int fd_stick = conectar_a_modulo(ip, puerto, logger_cpu, "Memory Stick");
                if (fd_stick != -1) {
                    t_stick_cpu* nuevo_stick = malloc(sizeof(t_stick_cpu));
                    nuevo_stick->socket = fd_stick;
                    nuevo_stick->base = base;
                    nuevo_stick->tamanio = tamanio;

                    pthread_mutex_lock(&mutex_sticks_conocidos);
                    list_add(sticks_conocidos, nuevo_stick);
                    pthread_mutex_unlock(&mutex_sticks_conocidos);
                    t_paquete* handshk = crear_paquete();
                    handshk->codigo_operacion = HANDSHAKE_CPU;
                    agregar_a_paquete(handshk, id_cpu, strlen(id_cpu) + 1);
                    enviar_paquete(handshk,fd_stick);
                    eliminar_paquete(handshk);
                    log_info(logger_cpu, "Nuevo Stick conectado - Base: %d, Tamaño: %d", base, tamanio);
                }
                list_destroy_and_destroy_elements(datos, free);
                break;
            }

            case RESPUESTA_OK: {
                t_list* basurita = recibir_paquete(socket);
                list_destroy_and_destroy_elements(basurita, free);
                sem_post(&sem_respuesta_memoria);
                break;
            }

            default: 
                log_error(logger_cpu, "Operación desconocida desde KM: %d", operacion);
                break;
        }
    }
    return NULL;
}
