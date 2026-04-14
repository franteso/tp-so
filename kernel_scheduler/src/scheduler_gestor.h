#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

// --- INCLUDES GLOBALES 
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/utils.h> 

// --- HERRAMIENTAS GLOBALES ---
extern t_log* scheduler_logger;
extern t_config* scheduler_config;

// --- VARIABLES DE RED Y PLANIFICACIÓN ---
extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* ALGORITMO_PLANIFICACION;
extern int QUANTUM;

#endif