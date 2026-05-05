#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "scheduler_gestor.h"
#include "iniciar_conexiones_kernel_scheduler.h"
#include "utils.h"

#include "colas_estados.h"

// DEFINICIÓN DE VARIABLES GLOBALES

t_log* logger_scheduler;
t_config* config_scheduler;

int socket_memoria;
pthread_mutex_t mutex_socket_memoria;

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

    // Inicialización
    log_info(logger_scheduler, "Inicializando estructuras y colas del sistema...");
    inicializar_colas();

    pthread_mutex_init(&mutex_socket_memoria, NULL);
    
    // 2. Actuamos como CLIENTE conectándonos a la Memoria
    socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "Kernel Memory");

    if (socket_memoria == -1) {
        log_error(logger_scheduler, "No se pudo conectar a Kernel Memory. Cerrando Scheduler...");
        // Dependiendo de tu diseño, podés hacer un exit o reintentar
        destruir_colas();
        exit(EXIT_FAILURE);
    }

    log_info(logger_scheduler, "## Conectado a Kernel Memory"); // Log obligatorio del TP

    // 3. Actuamos como SERVIDOR prendiendo el nuestro
    iniciar_servidor_modulo(puerto_escucha, logger_scheduler, "Kernel Scheduler", atender_cliente_scheduler);

    // (Esto se ejecuta si el servidor se apaga de forma controlada:
    destruir_colas();
    pthread_mutex_destroy(&mutex_socket_memoria);

    return 0;
}