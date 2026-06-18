#ifndef MEMORY_GESTOR_H_
#define MEMORY_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>
#include "utils.h"
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include "pcb.h"

// --- HERRAMIENTAS GLOBALES ---
extern t_log* logger_memory;
extern t_config* memory_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* puerto_escucha;
extern char* log_level;
extern int segment_max_size;
extern char* allocation_strategy;
extern int instruction_delay;
extern int compaction_delay;
extern char* scripts_basepath;

extern int file_size;
extern int block_size;
extern int total_bloques_swap;


// Estructura para almacenar las instrucciones de un proceso
typedef struct {
    int pid;
    t_contexto_ejecucion contexto;
    t_list* instrucciones; // Lista de char* (líneas del pseudocódigo)
    t_dictionary* segmentos_swap;
} t_proceso_memoria;


typedef struct {
    int socket;
    int tamanio;
    int base; 
    char ip[16];
    char puerto[10];
    pthread_mutex_t mutex_socket; // Mutex para serializar acceso al socket del stick
} t_mem_stick;

typedef struct {
    int base;
    int tamanio;
} t_hueco;

extern int total_mem_size;

// Variables globales para administrar procesos
extern t_dictionary* procesos_activos;
extern pthread_mutex_t mutex_procesos;

/// lista de sticks
extern t_list* sticks_conectados;
extern pthread_mutex_t mutex_sticks;

extern t_list* sockets_cpus;
extern pthread_mutex_t mutex_cpus;

//lista de huecos
extern t_list* huecos_libres;
extern pthread_mutex_t mutex_segment;

//lista de bloques libres
extern bool* swap_bloques_libres;
extern int socket_swap;
extern pthread_mutex_t mutex_swap;

extern int socket_scheduler;
extern pthread_mutex_t mutex_socket_scheduler;
extern int socket_scheduler_notificaciones;
extern pthread_mutex_t mutex_socket_notificaciones;

#endif