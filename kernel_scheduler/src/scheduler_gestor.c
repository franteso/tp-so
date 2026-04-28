#include "conexiones.h"
#include "scheduler_gestor.h"      
#include "utils.h" 
#include <stdlib.h>

char* PUERTO_ESCUCHA;
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
int QUANTUM;
char* LOG_LEVEL;
char* PLANIFICATION_ALGORITHM;
char** QUEUES_ALGORITHMS;     // ¡Ojo! Es char** (Puntero a puntero / Array de strings)
int RR_QUANTUM;
char* QUEUE_PREEMPTION;       // Lo podés leer como string y después evaluarlo
int SUSPENSION_TIMEOUT;

// INICIALIZACIÓN DEL GESTOR 
void inicializar_gestor(char* path_config)
 {

    // leemos el archivo de configuración
    config_scheduler = config_create(path_config);
    if (config_scheduler == NULL) {
        log_error(logger_scheduler, "Error Fatal: No se encontró el archivo config de scheduler.");
        exit(EXIT_FAILURE); 
    }

    // crgamos las variables globales
    PUERTO_ESCUCHA          = config_get_string_value(config_scheduler, "PUERTO_ESCUCHA");
    IP_MEMORIA              = config_get_string_value(config_scheduler, "IP_MEMORIA");
    PUERTO_MEMORIA          = config_get_string_value(config_scheduler, "PUERTO_MEMORIA");
    PLANIFICATION_ALGORITHM = config_get_string_value(config_scheduler, "PLANIFICATION_ALGORITHM");
    QUANTUM                 = config_get_int_value(config_scheduler, "QUANTUM");
    LOG_LEVEL               = config_get_string_value(config_scheduler,"LOG_LEVEL");
    QUEUES_ALGORITHMS       = config_get_array_value(config_scheduler, "QUEUES_ALGORITHMS");    
    RR_QUANTUM              = config_get_int_value(config_scheduler, "RR_QUANTUM");
    QUEUE_PREEMPTION        = config_get_string_value(config_scheduler, "QUEUE_PREEMPTION");   // Lo podés leer como string y después evaluarlo
    SUSPENSION_TIMEOUT      = config_get_int_value(config_scheduler, "SUSPENSION_TIMEOUT");

    log_info(logger_scheduler, "Configuración cargada correctamente.");
    log_info(logger_scheduler, "Algoritmo: %s | Quantum: %d", PLANIFICATION_ALGORITHM, QUANTUM);
}

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    while(1) {
        // TODO: int cod_op = recibir_operacion(socket_cliente); 
        // if (cod_op == -1) break; 
        
        break; // Borrar cuando se implemente la recepción de mensajes
    }

    log_info(logger_scheduler, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}