#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "scheduler_gestor.h"
#include "conexiones.h"
#include "utils.h"


// DEFINICIÓN DE VARIABLES GLOBALES

t_log* logger_scheduler;
t_config* config_scheduler;

char* puerto_escucha;
char* ip_memoria;
char* puerto_memoria;

int quantum;
char* planification_algorithm;
char* log_level;
char** queues_algorithms;     // ¡Ojo! Es char** (Puntero a puntero / Array de strings)
int rr_quantum;
char* queue_preemption;       // Lo podés leer como string y después evaluarlo
int suspension_timeout;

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
    puerto_escucha          = config_get_string_value(config_scheduler, "PUERTO_ESCUCHA");
    ip_memoria              = config_get_string_value(config_scheduler, "IP_MEMORIA");
    puerto_memoria          = config_get_string_value(config_scheduler, "PUERTO_MEMORIA");
    planification_algorithm = config_get_string_value(config_scheduler, "PLANIFICATION_ALGORITHM");
    quantum                 = config_get_int_value(config_scheduler, "QUANTUM");
    log_level               = config_get_string_value(config_scheduler,"LOG_LEVEL");
    queues_algorithms       = config_get_array_value(config_scheduler, "QUEUES_ALGORITHMS");    
    rr_quantum              = config_get_int_value(config_scheduler, "RR_QUANTUM");
    queue_preemption        = config_get_string_value(config_scheduler, "QUEUE_PREEMPTION");   // Lo podés leer como string y después evaluarlo
    suspension_timeout      = config_get_int_value(config_scheduler, "SUSPENSION_TIMEOUT");

    log_info(logger_scheduler, "Configuración cargada correctamente.");
    log_info(logger_scheduler, "Algoritmo: %s | Quantum: %d", planification_algorithm, quantum);
}
 
int main(int argc, char* argv[]) {

        logger_scheduler = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
        log_info(logger_scheduler, "Iniciando Kernel Scheduler...");

        if (argc < 3) {
        log_error(logger_scheduler, "Faltan parámetros. Uso: %s [Archivo Config] [Path Proceso Inicial]", argv[0]);
       // log_destroy(logger_scheduler);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    char* path_proceso_inicial = argv[2];
    // 1. Cargamos las variables del .config
    inicializar_gestor(path_config);
    
    // 2. Actuamos como CLIENTE conectándonos a la Memoria
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "Kernel Memory");

    if (socket_memoria == -1) {
        log_error(logger_scheduler, "No se pudo conectar a Kernel Memory. Cerrando Scheduler...");
        // Dependiendo de tu diseño, podés hacer un exit o reintentar
        exit(EXIT_FAILURE);
    }

    log_info(logger_scheduler, "## Conectado a Kernel Memory"); // Log obligatorio del TP

    // 3. Actuamos como SERVIDOR prendiendo el nuestro
    iniciar_servidor_modulo(puerto_escucha, logger_scheduler, "Kernel Scheduler", atender_cliente_scheduler);

    return 0;
}