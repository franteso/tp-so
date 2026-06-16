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

char* log_level;
char* ip_memoria;
char* puerto_memoria;
char* ip_scheduler;
char* puerto_scheduler;
char* id_cpu;

int socket_memoria;
int socket_kernel;

int pid_a_ejecutar=0;            
int hay_interrupcion=0;          
int motivo_interrupcion=0;       

sem_t hay_trabajo;               
pthread_mutex_t mutex_interrupcion; 

t_list* tabla_segmentos = NULL;
int segment_max_size = 0;

t_registro registros_cpu;
int motivo_salida = 0;
char* parametros_syscall[3] = {NULL, NULL, NULL};
int cant_parametros = 0;

t_list* sticks_conocidos = NULL;
pthread_mutex_t mutex_sticks_conocidos;
sem_t sem_respuesta_memoria;
sem_t sem_respuesta_instruccion;
sem_t sem_respuesta_contexto;
char* instruccion_recibida = NULL;

// 3. MAIN
int main(int argc, char* argv[]) {

    if (argc < 3) {
        printf("Error: faltan argumentos. Uso: ./bin/cpu [Archivo Config] [Identificador]\n");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];
    id_cpu = argv[2];
    char log_name[64];
    snprintf(log_name, sizeof(log_name), "cpu_%s.log", id_cpu);
    logger_cpu = log_create(log_name, "CPU", 1, LOG_LEVEL_INFO);
    inicializar_gestor(path_config);
    log_destroy(logger_cpu);
    logger_cpu = log_create(log_name, "CPU", 1, log_level_from_string(log_level));

    log_info(logger_cpu, "Iniciando módulo CPU...");
    log_info(logger_cpu, "Identificador recibido: %s", id_cpu);

    socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_cpu, "Kernel Memory");
    
    if (socket_memoria != -1) {
        t_paquete* handshake_memoria = crear_paquete();
        handshake_memoria->codigo_operacion = HANDSHAKE_CPU;
        agregar_a_paquete(handshake_memoria, id_cpu, strlen(id_cpu) + 1);
        enviar_paquete(handshake_memoria, socket_memoria);
        eliminar_paquete(handshake_memoria);

        recibir_operacion(socket_memoria);
        t_list* lista_memoria = recibir_paquete(socket_memoria);
        segment_max_size = *(int*) list_get(lista_memoria,0);
        list_clean_and_destroy_elements(lista_memoria,free);
    }

    socket_kernel = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_cpu, "Kernel Scheduler");
    
    if (socket_kernel != -1) {
        int id_numerico = atoi(id_cpu);
        t_paquete* handshake_cpu = crear_paquete();
        handshake_cpu->codigo_operacion = HANDSHAKE_CPU;
        agregar_a_paquete(handshake_cpu, &id_numerico, sizeof(int));
        enviar_paquete(handshake_cpu, socket_kernel);
        eliminar_paquete(handshake_cpu);
    }

    if (socket_memoria == -1 || socket_kernel == -1) {
        log_error(logger_cpu, "No se pudo iniciar CPU porque falló una conexión.");
        return EXIT_FAILURE;
    }
    
    sem_init(&hay_trabajo, 0, 0);
    sem_init(&sem_respuesta_memoria, 0, 0);
    sem_init(&sem_respuesta_instruccion, 0, 0);
    sem_init(&sem_respuesta_contexto, 0, 0);
    pthread_mutex_init(&mutex_interrupcion, NULL);
    pthread_mutex_init(&mutex_sticks_conocidos, NULL);
    sticks_conocidos = list_create();

    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria, NULL, listen_memoria, &socket_memoria);
    pthread_detach(hilo_memoria);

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