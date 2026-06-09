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