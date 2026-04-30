#ifndef MEMORY_GESTOR_H_
#define MEMORY_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <commons/collections/list.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>
#include "./utils.h"

// --- HERRAMIENTAS GLOBALES ---
extern t_log* logger_memory;
extern t_config* memory_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* PUERTO_ESCUCHA;
extern char* LOG_LEVEL;
extern int SEGMENT_MAX_SIZE;
extern char* ALLOCATION_STRATEGY;
extern int INSTRUCTION_DELAY;
extern int COMPACTION_DELAY;
extern char* SCRIPTS_BASEPATH;

void* atender_cliente_memoria(void* arg);
void inicializar_gestor(char* path_config);

// --- ESTRUCTURA DE PROCESO EN MEMORIA ---
typedef struct {
    uint32_t pid;
    char* path_instrucciones;
    t_list* instrucciones;
} t_proceso_memoria;

// --- LISTA GLOBAL DE PROCESOS EN MEMORIA ---
extern t_list* procesos_memoria;

// --- FUNCIONES DE GESTIÓN DE PROCESOS ---
void crear_proceso_memoria(uint32_t pid, char* path_relativo);
char* obtener_instruccion(uint32_t pid, uint32_t pc);
#endif