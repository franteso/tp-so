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


t_log* logger_scheduler;
t_config* config_scheduler;

int socket_memoria;
int socket_memoria_eventos;
pthread_mutex_t mutex_socket_memoria;
int socket_io_sleep = -1;
int socket_io_stdin = -1;
int socket_io_stdout = -1;


char* puerto_escucha;
char* ip_memoria;
char* puerto_memoria;

int quantum;
char* planification_algorithm;
char* log_level;
char** queues_algorithms;    
int rr_quantum;
char* queue_preemption;     
int suspension_timeout;

 
int main(int argc, char* argv[]) {
    logger_scheduler = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
    log_info(logger_scheduler, "Iniciando Kernel Scheduler...");

    if (argc < 3) {
        log_error(logger_scheduler, "Faltan parámetros. Uso: %s [Archivo Config] [Path Proceso Inicial]", argv[0]);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    char* path_proceso_inicial = argv[2];

    // INICIALIZACIÓN DE INFRAESTRUCTURA INTERNA
    inicializar_gestor(path_config);

    log_info(logger_scheduler, "Inicializando estructuras y colas del sistema...");
    inicializar_colas();

    inicializar_gestor_recursos();
    
    // Preparamos el candado de red para no chocar al hablar con la Memoria
    pthread_mutex_init(&mutex_socket_memoria, NULL);
    
        socket_memoria_eventos = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "KM Eventos");
    if(socket_memoria_eventos != -1) {
        t_paquete* handshake_eventos = crear_paquete();
        handshake_eventos->codigo_operacion = HANDSHAKE_SCHEDULER_EVENTOS; 
        enviar_paquete(handshake_eventos, socket_memoria_eventos);
        eliminar_paquete(handshake_eventos);

        pthread_t hilo_eventos_memoria;
        pthread_create(&hilo_eventos_memoria, NULL, escuchar_eventos_memoria, &socket_memoria_eventos);
        pthread_detach(hilo_eventos_memoria);
    } else {
        log_warning(logger_scheduler, "No se pudo establecer el canal de eventos con Kernel Memory.");
    }
    socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "Kernel Memory");

    if (socket_memoria == -1) {
        log_error(logger_scheduler, "No se pudo conectar a Kernel Memory. Cerrando Scheduler...");
        destruir_colas(); 
        exit(EXIT_FAILURE);
    }
    t_paquete* handshake = crear_paquete();
    handshake->codigo_operacion = HANDSHAKE_SCHEDULER;
    enviar_paquete(handshake, socket_memoria);
    eliminar_paquete(handshake);
    log_info(logger_scheduler, "## Conectado a Kernel Memory");



    pthread_t hilo_largo_plazo;
    pthread_create(&hilo_largo_plazo, NULL, hilo_planificador_largo_plazo, NULL);
    pthread_detach(hilo_largo_plazo); 
    
    
    inicializar_corto_plazo();
    pthread_t hilo_corto_plazo;
    pthread_create(&hilo_corto_plazo, NULL, hilo_planificador_corto_plazo, NULL);
    pthread_detach(hilo_corto_plazo);

    inicializar_proceso_inicial(path_proceso_inicial, 0);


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
    
    log_info(logger_scheduler, "Apagado finalizado. ¡Adiós!");
    log_destroy(logger_scheduler);

    return 0;
}