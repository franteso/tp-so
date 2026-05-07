#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "scheduler_gestor.h"
#include "iniciar_conexiones_kernel_scheduler.h"
#include "largo_plazo.h"
#include "corto_plazo.h"
#include "recursos.h"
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

    // ─── FASE 0: INICIO Y VALIDACIÓN DE PARÁMETROS ───
    logger_scheduler = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
    log_info(logger_scheduler, "Iniciando Kernel Scheduler...");

    if (argc < 3) {
        log_error(logger_scheduler, "Faltan parámetros. Uso: %s [Archivo Config] [Path Proceso Inicial]", argv[0]);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    char* path_proceso_inicial = argv[2];

    // ─── FASE 1: INICIALIZACIÓN DE INFRAESTRUCTURA INTERNA ───
    // 1.1 Cargamos las variables globales desde el archivo .config
    inicializar_gestor(path_config);

    // 1.2 Creamos las colas, semáforos y mutex de los estados (NEW, READY, etc.)
    log_info(logger_scheduler, "Inicializando estructuras y colas del sistema...");
    inicializar_colas();

    inicializar_gestor_recursos();
    // (Opcional: Si querés dejar un recurso creado por defecto para probar)
    // crear_recurso("IMPRESORA");
    
    // 1.3 Preparamos el candado de red para no chocar al hablar con la Memoria
    pthread_mutex_init(&mutex_socket_memoria, NULL);
    

    // ─── FASE 2: CONEXIÓN EXTERNA (CLIENTE) ───
    // Nos conectamos a Kernel Memory ANTES de aceptar a nadie más
    socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "Kernel Memory");

    if (socket_memoria == -1) {
        log_error(logger_scheduler, "No se pudo conectar a Kernel Memory. Cerrando Scheduler...");
        destruir_colas(); // Evitamos memory leaks si fallamos temprano
        exit(EXIT_FAILURE);
    }
    log_info(logger_scheduler, "## Conectado a Kernel Memory"); // Log obligatorio del TP


    // ─── FASE 3: ARRANQUE DEL PLANIFICADOR DE LARGO PLAZO ───
    // 3.1 Prendemos el hilo que sacará procesos de NEW para enviarlos a Memoria
    pthread_t hilo_largo_plazo;
    pthread_create(&hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, NULL);
    pthread_detach(hilo_largo_plazo); // Se desprende para correr en segundo plano
    
    
    inicializar_corto_plazo();
    pthread_t hilo_corto_plazo;
    pthread_create(&hilo_corto_plazo, NULL, hilo_planificador_corto_plazo, NULL);
    pthread_detach(hilo_corto_plazo);

    // 3.2 Creamos el PID 0. Esto lo mete en NEW y "despierta" automáticamente al hilo anterior
    inicializar_proceso_inicial(path_proceso_inicial);


    // ─── FASE 4: INICIO DEL SERVIDOR PRINCIPAL (BLOQUEANTE) ───
    // Prendemos nuestro puerto para escuchar a las CPUs y módulos de I/O.
    // IMPORTANTE: El programa se queda atrapado adentro de esta función en un while(1)
    iniciar_servidor_modulo(puerto_escucha, logger_scheduler, "Kernel Scheduler", atender_cliente_scheduler);


    // ─── FASE 5: APAGADO CONTROLADO ───
    // El programa solo llega a esta línea si el servidor principal se rompe o se apaga manualmente
    log_info(logger_scheduler, "Iniciando apagado controlado del Kernel Scheduler...");
    
    // 1. Destruimos las colas de los estados (tu función de colas_estados.c)
    destruir_colas(); 
    
    // 2. Destruimos el gestor de recursos (la función que armamos recién en recursos.c)
    liberar_gestor_recursos(); 
    
    // 3. Destruimos los candados globales
    pthread_mutex_destroy(&mutex_socket_memoria);
    
    // 4. Liberamos la memoria de la configuración (Súper importante para evitar leaks)
    config_destroy(config_scheduler); 
    
    // 5. Destruimos el logger al final de todo (para que pueda loguear todo lo anterior)
    log_info(logger_scheduler, "Apagado finalizado. ¡Adiós!");
    log_destroy(logger_scheduler);

    // return EXIT_SUCCESS; // Mejor usar EXIT_SUCCESS que 0, queda más profesional

    return 0;
}