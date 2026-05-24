#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include "cpu_gestor.h"
#include "iniciar_conexiones_cpu.h"
#include "utils.h"
#include "operaciones_cpu.h"
// 1. VARIABLES GLOBALES
t_log* logger_cpu;
t_config* config_cpu;

char* ip_memoria;
char* puerto_memoria;
char* ip_scheduler;
char* puerto_scheduler;
char* ip_memory_stick;     
char* puerto_memory_stick;

int socket_memoria;
int socket_kernel;
int socket_memory_stick;

int pid_a_ejecutar=0;            
int hay_interrupcion=0;          
int motivo_interrupcion=0;       

sem_t hay_trabajo;               
pthread_mutex_t mutex_interrupcion; 

t_registro registros_cpu;
int motivo_salida = 0;
char* parametros_syscall[3] = {NULL, NULL, NULL};
int cant_parametros = 0;

// 3. MAIN
int main(int argc, char* argv[]) {

    logger_cpu = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    log_info(logger_cpu, "Iniciando módulo CPU...");

    if (argc < 3) {
        log_error(logger_cpu, "Error: faltan argumentos. Uso: ./bin/cpu [Archivo Config] [Identificador]");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];
    char* id_cpu = argv[2];

    log_info(logger_cpu, "Identificador recibido: %s", id_cpu);

    inicializar_gestor(path_config);

    socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_cpu, "Kernel Memory");
    socket_kernel = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_cpu, "Kernel Scheduler");
    
    // --- NUEVO: HANDSHAKE DE LA CPU ---
    int id_numerico = atoi(id_cpu);
    t_paquete* handshake_cpu = crear_paquete();
    handshake_cpu->codigo_operacion = id_numerico; // Mandamos el 1 como operación
    enviar_paquete(handshake_cpu, socket_kernel);
    eliminar_paquete(handshake_cpu);
    
    socket_memory_stick = conectar_a_modulo(ip_memory_stick, puerto_memory_stick, logger_cpu, "Memory Stick");

    if (socket_memoria == -1 || socket_kernel == -1 || socket_memory_stick == -1) {
        log_error(logger_cpu, "No se pudo iniciar CPU porque falló una conexión.");
        return EXIT_FAILURE;
    }

    sem_init(&hay_trabajo, 0, 0);
    pthread_mutex_init(&mutex_interrupcion, NULL);

    log_info(logger_cpu, "CPU iniciada y conectada a todos los módulos.");

    pthread_t hilo_listener;
    pthread_create(&hilo_listener, NULL, listen_scheduler, &socket_kernel);
    pthread_detach(hilo_listener);  
    log_info(logger_cpu, "creo hilo escuchando interrupciones del scheduler");

    while (1) {
        sem_wait(&hay_trabajo);
        int motivo = ejecutar_proceso_en_cpu(pid_a_ejecutar);
        devolver_proceso(pid_a_ejecutar, motivo);
    }

    return 0;
}