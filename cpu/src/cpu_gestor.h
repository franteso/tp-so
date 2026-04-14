#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/utils.h>

// --- HERRAMIENTAS GLOBALES ---
extern t_log* cpu_logger;
extern t_config* cpu_config;

// --- VARIABLES DE RED Y EJECUCIÓN ---
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_SCHEDULER;
extern char* PUERTO_SCHEDULER;
extern int RETARDO_INSTRUCCION;

#endif