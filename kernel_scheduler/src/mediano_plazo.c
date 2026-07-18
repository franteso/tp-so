#include "mediano_plazo.h"
#include "colas_estados.h"
#include "scheduler_gestor.h" 
#include "iniciar_conexiones_kernel_scheduler.h"
#include "utils.h"
#include "manejo_pcb.h"
#include "recursos.h"
#include <unistd.h>
#include <stdlib.h>
#include <commons/string.h>
#include <string.h>

t_dictionary* stdin_pendientes = NULL;
pthread_mutex_t mutex_stdin_pendientes;

extern t_dictionary* pids_en_limbo_io;
extern pthread_mutex_t mutex_limbo;

void* cronometro_suspension(void* arg) {
    t_args_suspension* args = (t_args_suspension*) arg;
    uint32_t pid = args->pid_a_vigilar;
    uint32_t id_bloqueo = args->id_bloqueo;
    free(args);

    usleep(suspension_timeout * 1000); 

    // verificamos si el proceso sigue bloqueado en el I/O
    t_pcb* pcb_a_suspender = desencolar_de_block_por_pid_y_bloqueo(pid, id_bloqueo);

    if (pcb_a_suspender != NULL) {
        log_info(logger_scheduler, "Tiempo de suspensión cumplido para PID: %d", pid);

        // le avisamos al kernel_memory que lo mande a swap
        t_paquete* paquete_susp = crear_paquete();
        paquete_susp->codigo_operacion = SUSPENDER_PROCESO;
        agregar_a_paquete(paquete_susp, &pid, sizeof(uint32_t));
        
       
        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(paquete_susp, socket_memoria);
        int respuesta = recibir_operacion(socket_memoria); 
        
        t_list* paquete_vacio = recibir_paquete(socket_memoria);
        list_destroy_and_destroy_elements(paquete_vacio, free);

        if (respuesta == RESPUESTA_OK) {
            // OK
        }
        pthread_mutex_unlock(&mutex_socket_memoria);
        
        eliminar_paquete(paquete_susp);

        // si kernel_memory nos da el OK de que guardó todo, lo metemos en la cola SUSP_BLOCK
        if (respuesta == RESPUESTA_OK) {
            encolar_en_susp_block(pcb_a_suspender); 

            // sacar del limbo al proceso
            char* key_pid = string_itoa(pid);
            pthread_mutex_lock(&mutex_limbo);
            bool termino_io = dictionary_has_key(pids_en_limbo_io, key_pid);
            if (termino_io) {
                // Borramos la bandera porque ya nos hicimos cargo
                void* data = dictionary_remove(pids_en_limbo_io, key_pid);
                free(data);
            }
            pthread_mutex_unlock(&mutex_limbo);

            if (termino_io) {
                log_info(logger_scheduler, "Rescatando PID %d: I/O completada mientras iba a SWAP. Pasando a SUSP_READY", pid);
                t_pcb* pcb_rescatado = desencolar_de_susp_block_por_pid(pid);
                
                if (pcb_rescatado != NULL) {
                    encolar_en_susp_ready(pcb_rescatado);
                    // Forzamos al mediano plazo a que evalúe si hay memoria para traerlo de vuelta
                    revisar_y_des_suspender_procesos(); 
                }
            }
            free(key_pid);
        } else {
             log_error(logger_scheduler, "Error crítico: Kernel Memory falló al suspender PID: %d", pid);
             t_paquete* paquete_fin = crear_paquete();
            paquete_fin->codigo_operacion = FINALIZAR_PROCESO;
            agregar_a_paquete(paquete_fin, &pid, sizeof(uint32_t));
            
            pthread_mutex_lock(&mutex_socket_memoria);
            enviar_paquete(paquete_fin, socket_memoria);
            recibir_operacion(socket_memoria); 
            t_list* paq_vacio = recibir_paquete(socket_memoria);
            list_destroy_and_destroy_elements(paq_vacio, free);
            pthread_mutex_unlock(&mutex_socket_memoria);
            eliminar_paquete(paquete_fin);

            liberar_mutex_retenidos_por_pid(pid);

            t_estado estado_anterior = pcb_a_suspender->estado;
            pcb_a_suspender->estado = EXIT;
            log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pid, estado_a_string(estado_anterior));
            log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de OUT_OF_MEMORY", pid);
 
            destruir_pcb(pcb_a_suspender);
            revisar_y_des_suspender_procesos();
        }
    } 
    return NULL;
}

void* cronometro_suspension_mutex(void* arg) {
    t_args_suspension_mutex* args = (t_args_suspension_mutex*) arg;
    uint32_t pid = args->pid_a_vigilar;
    char* nombre_mutex = args->nombre_mutex;

    usleep(suspension_timeout * 1000); 

    pthread_mutex_lock(&mutex_tabla_recursos);
    t_recurso* recurso = dictionary_get(tabla_recursos, nombre_mutex);
    
    if (recurso != NULL) {
        pthread_mutex_lock(&(recurso->mutex_interno));
        t_list* lista = recurso->cola_bloqueados->elements;
        for (int i = 0; i < list_size(lista); i++) {
            t_pcb* pcb = list_get(lista, i);
            if (pcb->pid == pid && pcb->estado == BLOCK && pcb->id_bloqueo == args->id_bloqueo) {
                log_info(logger_scheduler, "Tiempo de suspensión cumplido para PID: %d en Mutex '%s'", pid, nombre_mutex);

                t_paquete* paquete_susp = crear_paquete();
                paquete_susp->codigo_operacion = SUSPENDER_PROCESO;
                agregar_a_paquete(paquete_susp, &pid, sizeof(uint32_t));
                
                pthread_mutex_lock(&mutex_socket_memoria);
                enviar_paquete(paquete_susp, socket_memoria);
                int respuesta = recibir_operacion(socket_memoria); 
                t_list* paquete_vacio = recibir_paquete(socket_memoria);
                list_destroy_and_destroy_elements(paquete_vacio, free);
                pthread_mutex_unlock(&mutex_socket_memoria);
                eliminar_paquete(paquete_susp);

                if (respuesta == RESPUESTA_OK) {
                    pcb->estado = SUSP_BLOCK;
                    pthread_mutex_lock(&mutex_susp_block);
                    queue_push(cola_susp_block, pcb); 
                    pthread_mutex_unlock(&mutex_susp_block);
                    log_info(logger_scheduler, "## (%d) Pasa del estado BLOCK al estado SUSP_BLOCK esperando Mutex", pid);
                } else {
                    log_error(logger_scheduler, "Error crítico: Kernel Memory falló al suspender PID: %d por Mutex", pid);
                    
                    list_remove(lista, i);
                    
                    t_paquete* paquete_fin = crear_paquete();
                    paquete_fin->codigo_operacion = FINALIZAR_PROCESO;
                    agregar_a_paquete(paquete_fin, &pid, sizeof(uint32_t));
                    
                    pthread_mutex_lock(&mutex_socket_memoria);
                    enviar_paquete(paquete_fin, socket_memoria);
                    recibir_operacion(socket_memoria); 
                    t_list* paq_vacio = recibir_paquete(socket_memoria);
                    list_destroy_and_destroy_elements(paq_vacio, free);
                    pthread_mutex_unlock(&mutex_socket_memoria);
                    eliminar_paquete(paquete_fin);

                    liberar_mutex_retenidos_por_pid(pid);

                    t_estado estado_anterior = pcb->estado;
                    pcb->estado = EXIT;
                    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXIT", pid, estado_a_string(estado_anterior));
                    log_info(logger_scheduler, "## (%d) finalizó su ejecución con motivo de OUT_OF_MEMORY", pid);
         
                    destruir_pcb(pcb);
                    revisar_y_des_suspender_procesos();
                }
                break; 
            }
        }
        pthread_mutex_unlock(&(recurso->mutex_interno));
    }
    pthread_mutex_unlock(&mutex_tabla_recursos);
    free(args->nombre_mutex);
    free(args);
    return NULL;
}

static void procesar_stdin_pendiente(t_pcb* pcb) {
    char* key_pid = string_itoa(pcb->pid);
    
    pthread_mutex_lock(&mutex_stdin_pendientes);
    t_stdin_pendiente* pendiente = (t_stdin_pendiente*) dictionary_remove(stdin_pendientes, key_pid);
    pthread_mutex_unlock(&mutex_stdin_pendientes);
    
    if (pendiente != NULL) {
        uint32_t pid = pcb->pid;
        uint32_t tamanio = strlen(pendiente->texto) + 1;
        
        log_info(logger_scheduler, "Escribiendo STDIN pendiente en Memoria para PID: %d", pid);
        
        t_paquete* peticion_escritura = crear_paquete();
        peticion_escritura->codigo_operacion = ESCRIBIR_MEMORIA;
        agregar_a_paquete(peticion_escritura, &pid, sizeof(uint32_t));
        agregar_a_paquete(peticion_escritura, &(pendiente->dir_fisica), sizeof(uint32_t));
        agregar_a_paquete(peticion_escritura, &tamanio, sizeof(uint32_t));
        agregar_a_paquete(peticion_escritura, pendiente->texto, tamanio);
        
        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(peticion_escritura, socket_memoria);
        int resp = recibir_operacion(socket_memoria);
        t_list* paquete_vacio = recibir_paquete(socket_memoria);
        list_destroy_and_destroy_elements(paquete_vacio, free);
        pthread_mutex_unlock(&mutex_socket_memoria);
        
        if (resp == RESPUESTA_OK) {
            log_info(logger_scheduler, "STDIN pendiente escrito correctamente para PID %d", pid);
        } else {
            log_error(logger_scheduler, "Error escribiendo STDIN pendiente para PID %d", pid);
        }
        
        eliminar_paquete(peticion_escritura);
        free(pendiente->texto);
        free(pendiente);
    }
    
    free(key_pid);
}

void revisar_y_des_suspender_procesos() {
    pthread_mutex_lock(&mutex_susp_ready);

    if(queue_is_empty(cola_susp_ready)){
        pthread_mutex_unlock(&mutex_susp_ready);
        return;
    }
    log_info(logger_scheduler, "Mediano Plazo: Revisando cola SUSP_READY por espacio libre...");
    t_list* lista_susp = cola_susp_ready->elements;
    
    for (int nivel_prioridad_actual = 0; nivel_prioridad_actual < cantidad_niveles_prioridad; nivel_prioridad_actual++) {
        int i = 0;
        while(i < list_size(lista_susp)){
            t_pcb* pcb_tentativo = list_get(lista_susp, i);
            
            if (pcb_tentativo->prioridad != nivel_prioridad_actual) {
                i++;
                continue;
            }
                
            t_paquete* paquete_dessusp = crear_paquete();
            paquete_dessusp->codigo_operacion = DESSUSPENDER_PROCESO;
            agregar_a_paquete(paquete_dessusp, &(pcb_tentativo->pid), sizeof(uint32_t));
            
            pthread_mutex_lock(&mutex_socket_memoria);
            enviar_paquete(paquete_dessusp, socket_memoria);
            
            int respuesta = recibir_operacion(socket_memoria);
            t_list* paquete_vacio = recibir_paquete(socket_memoria); 
            list_destroy_and_destroy_elements(paquete_vacio, free);
            
            pthread_mutex_unlock(&mutex_socket_memoria);
            eliminar_paquete(paquete_dessusp);

            if(respuesta == RESPUESTA_OK){
                t_pcb* pcb_real = list_remove(lista_susp, i);
                pthread_mutex_unlock(&mutex_susp_ready);
                
                procesar_stdin_pendiente(pcb_real);
                
                encolar_en_ready(pcb_real);
                pthread_mutex_lock(&mutex_susp_ready);
                nivel_prioridad_actual = -1;
                break;
            } else {
                i++;
            }
        }
    }
    
    pthread_mutex_unlock(&mutex_susp_ready);
}