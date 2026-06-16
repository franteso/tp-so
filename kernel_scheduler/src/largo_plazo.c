#include "largo_plazo.h"
#include "scheduler_gestor.h"
#include "colas_estados.h"
#include "manejo_pcb.h"
#include "utils.h"
#include <string.h>


uint32_t generador_pid = 0; 

void inicializar_proceso_inicial(char* path_script, uint32_t prioridad) {
    t_pcb* pcb_inicial = crear_pcb(generador_pid, path_script, prioridad);
    generador_pid++; 
    log_info(logger_scheduler, "## (%d) Se crea el proceso - Estado: NEW", pcb_inicial->pid); 
    encolar_en_new(pcb_inicial); 
}

void* hilo_planificador_largo_plazo(void* arg) {
    log_info(logger_scheduler, "Planificador de Largo Plazo iniciado.");
    
    while(1) {
        sem_wait(&sem_procesos_new);
        
        t_pcb* pcb_actual = desencolar_de_new();
        if (pcb_actual == NULL) continue;
        
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = CREAR_PROCESO; 
        
        agregar_a_paquete(paquete, &(pcb_actual->pid), sizeof(uint32_t));
        int tamanio_path = strlen(pcb_actual->path_script) + 1;
        agregar_a_paquete(paquete, pcb_actual->path_script, tamanio_path);

        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(paquete, socket_memoria);
        eliminar_paquete(paquete);
        log_info(logger_scheduler,"esperando confirmacion");
        int respuesta = recibir_operacion(socket_memoria);

        log_info(logger_scheduler,"confirmacion recibida");

        if(respuesta == RESPUESTA_OK) { 
            //t_list* paquete_vacio = recibir_paquete(socket_memoria);
            //log_info(logger_scheduler,"recibi el paquete");
            //list_destroy_and_destroy_elements(paquete_vacio, free);
            log_info(logger_scheduler, "Memoria confirmó estructuras para PID %d", pcb_actual->pid);
            encolar_en_ready(pcb_actual); 
        } else {
            log_error(logger_scheduler, "Error de Kernel Memory al crear PID %d. Destruyendo...", pcb_actual->pid);
            destruir_pcb(pcb_actual);
        }
        pthread_mutex_unlock(&mutex_socket_memoria);


    }
    
    return NULL;
}