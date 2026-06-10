#include "largo_plazo.h"
#include "scheduler_gestor.h"
#include "colas_estados.h"
#include "manejo_pcb.h"
#include "utils.h"
#include <string.h>

// Inicializamos el generador para que el primer proceso sea el PID 0
uint32_t generador_pid = 0; 

void inicializar_proceso_inicial(char* path_script) {
    t_pcb* pcb_inicial = crear_pcb(generador_pid, path_script);
    generador_pid++; 
    log_info(logger_scheduler, "## (%d) Se crea el proceso - Estado: NEW", pcb_inicial->pid); 
    encolar_en_new(pcb_inicial); 
}

void* hilo_planificador_largo_plazo(void* arg) {
    log_info(logger_scheduler, "Planificador de Largo Plazo iniciado.");

    while(1) {
        sem_wait(&sem_procesos_largo_plazo);
        t_pcb* pcb_actual = NULL;
        int es_des_suspension = 0;

        // por la prioridad que se establece primero hay que traer los susp_ready
        pcb_actual = desencolar_de_susp_ready();
        
        if (pcb_actual != NULL) {
            es_des_suspension = 1;
        } else {
            pcb_actual = desencolar_de_new();
        }
    
        // por si algo fallo
        if (pcb_actual == NULL) continue;
        
        int respuesta;
        int operacion_resuelta = 0;

        while(!operacion_resuelta){
            t_paquete* paquete = crear_paquete();

            if(es_des_suspension){
                paquete-> codigo_operacion = DESSUSPENDER_PROCESO;
                agregar_a_paquete(paquete, &(pcb_actual->pid), sizeof(uint32_t));
            } else {
                paquete->codigo_operacion = CREAR_PROCESO;
                agregar_a_paquete(paquete, &(pcb_actual->pid), sizeof(uint32_t)); 
                int tamanio_path = strlen(pcb_actual->path_script) + 1;
                agregar_a_paquete(paquete, pcb_actual->path_script, tamanio_path);
            }
            
            pthread_mutex_lock(&mutex_socket_memoria);   
            enviar_paquete(paquete, socket_memoria);
            eliminar_paquete(paquete);
            
            // el memory responde
            respuesta = recibir_operacion(socket_memoria);
            
            if(respuesta == COMPACTACION_NECESARIA){
                log_warning(logger_scheduler, "Memoria requiere compactación. Solicitando INICIAR_COMPACTACION...");
                t_paquete* paquete_comp = crear_paquete();
                paquete_comp->codigo_operacion = INICIAR_COMPACTACION;
                enviar_paquete(paquete_comp, socket_memoria);
                eliminar_paquete(paquete_comp);

                int resp_comp = recibir_operacion(socket_memoria);
                pthread_mutex_unlock(&mutex_socket_memoria);

                if(resp_comp == COMPACTACION_OK || resp_comp == RESPUESTA_OK){
                    log_info(logger_scheduler, "Compactación finalizada. Reintentando enviar proceso %d...", pcb_actual->pid);
                } else {
                    log_error(logger_scheduler, "Error crítico al compactar en Memoria.");
                    respuesta = resp_comp; 
                    operacion_resuelta = 1;
                }
            } else{
                pthread_mutex_unlock(&mutex_socket_memoria);
                operacion_resuelta = 1;
            }
    }
    if(respuesta == RESPUESTA_OK) { 
        if (es_des_suspension) {
            log_info(logger_scheduler, "Memoria cargó de nuevo en RAM al PID %d desde SWAP", pcb_actual->pid);
        } else {
            log_info(logger_scheduler, "Memoria confirmó estructuras para PID %d", pcb_actual->pid);
        }
        encolar_en_ready(pcb_actual); 
        } else {
            log_error(logger_scheduler, "Rechazado por Kernel Memory (PID %d). Destruyendo...", pcb_actual->pid);
            destruir_pcb(pcb_actual);
        }
    }
    return NULL;

}