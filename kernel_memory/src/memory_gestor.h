#ifndef MEMORY_GESTOR_H_
#define MEMORY_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include "./utils.h"

// --- HERRAMIENTAS GLOBALES ---
extern t_log* logger_memory;
extern t_config* memory_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* PUERTO_ESCUCHA;


extern int tam_memoria;
extern int tam_pagina;
extern int retardo_respuesta;
extern char* log_level;
extern int segment_max_size;
extern char* allocation_strategy;
extern int instruction_delay;
extern int compaction_delay;
extern char* scripts_basepath;

#endif