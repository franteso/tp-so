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


// Estructura para almacenar las instrucciones de un proceso
typedef struct {
    int pid;
    t_contexto_ejecucion contexto;
    t_list* instrucciones; // Lista de char* (líneas del pseudocódigo)
} t_proceso_memoria;

// Variables globales para administrar procesos
extern t_dictionary* procesos_activos;
extern pthread_mutex_t mutex_procesos;


#endif