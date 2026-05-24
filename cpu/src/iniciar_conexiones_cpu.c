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
                memcpy(&registros_cpu, list_get(paquete, 1), sizeof(t_registro));
                list_destroy_and_destroy_elements(paquete, free);
                sem_post(&hay_trabajo);
            
            }
            break;

            case INTERRUPCION_QUANTUM:
            {   
                log_info(logger_cpu, "## Interrupción recibida"); 
                pthread_mutex_lock(&mutex_interrupcion);
                hay_interrupcion = 1;
                motivo_interrupcion = INTERRUPCION_QUANTUM;
                pthread_mutex_unlock(&mutex_interrupcion);
            }
            break;

            case INTERRUPCION_DESALOJO:
            {    
                log_info(logger_cpu, "## Interrupción recibida");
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
    ip_memory_stick     = config_get_string_value(config_cpu, "IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config_cpu, "PUERTO_MEMORY_STICK");

    log_info(logger_cpu, "Configuración cargada correctamente.");
}

