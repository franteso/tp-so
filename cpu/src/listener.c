#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "utils.h"
#include "cpu_gestor.h"
#include "operaciones_cpu.h"


void* listen_scheduler(void* socket_kernel)
{
    int socket = *(int*)socket_kernel;
    while (1)
    {
        int operacion = recibir_operacion(socket);

        if (operacion == -1)
        {
            log_error(logger_cpu, "El Kernel se desconectó, cerrando cpu");
            return NULL;
        }
        switch (operacion)
        {
            case DESPACHAR_PROCESO:
            {
                t_list* paquete = recibir_paquete(socket);
                pid_a_ejecutar = *(int*)list_get(paquete, 0);
                list_destroy_and_destroy_elements(paquete, free);
                sem_post(&hay_trabajo);
            
            }
            break;

            case INTERRUPCION_QUANTUM:
            {    
                pthread_mutex_lock(&mutex_interrupcion);
                hay_interrupcion = 1;
                motivo_interrupcion = INTERRUPCION_QUANTUM;
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            case INTERRUPCION_DESALOJO:
            {    
                pthread_mutex_lock(&mutex_interrupcion);
                hay_interrupcion = 1;
                motivo_interrupcion = INTERRUPCION_DESALOJO;
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            default: log_error(logger_cpu, "Operación desconocida");
            break;
        }
    }
}