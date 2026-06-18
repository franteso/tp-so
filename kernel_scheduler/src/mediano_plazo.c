#include "mediano_plazo.h"
#include "colas_estados.h"
#include "scheduler_gestor.h" 
#include "utils.h"
#include <unistd.h>
#include <stdlib.h>

void* cronometro_suspension(void* arg) {
    t_args_suspension* args = (t_args_suspension*) arg;
    uint32_t pid = args->pid_a_vigilar;
    free(args);

    usleep(suspension_timeout * 1000); 

    // verificamos si el proceso sigue bloqueado en el I/O
    t_pcb* pcb_a_suspender = desencolar_de_block_por_pid(pid);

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
        } else {
             log_error(logger_scheduler, "Error crítico: Kernel Memory falló al suspender PID: %d", pid);
        }
    } 
    return NULL;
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
    while(i< list_size(lista_susp)){
        t_pcb* pcb_tentativo = list_get(lista_susp, i);
        
        if (pcb_tentativo->prioridad != nivel_prioridad_actual) {
                i++;
                continue;
            }
            
        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = DESSUSPENDER_PROCESO;
        agregar_a_paquete(paquete, &(pcb_tentativo->pid), sizeof(uint32_t));
        
        pthread_mutex_lock(&mutex_socket_memoria);
        enviar_paquete(paquete, socket_memoria);
        eliminar_paquete(paquete);
        int respuesta = recibir_operacion(socket_memoria);
        t_list* paquete_vacio = recibir_paquete(socket_memoria);
        list_destroy_and_destroy_elements(paquete_vacio, free);
        if(respuesta == RESPUESTA_OK){
            // OK
        }
        pthread_mutex_unlock(&mutex_socket_memoria);

        if(respuesta == RESPUESTA_OK){
            t_pcb* pcb_real = list_remove(lista_susp, i);
            pthread_mutex_unlock(&mutex_susp_ready);
            encolar_en_ready(pcb_real);
            pthread_mutex_lock(&mutex_susp_ready);
            nivel_prioridad_actual = -1;
            break;
        }else{
            i++;
        }
    }
    }
    
    pthread_mutex_unlock(&mutex_susp_ready);

}