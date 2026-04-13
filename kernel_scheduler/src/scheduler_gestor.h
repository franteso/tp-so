#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// Herramientas globales
extern t_log* scheduler_logger;
extern t_config* scheduler_config;

// Variables de Red 
extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;

// Variables de Planificación
extern char* ALGORITMO_PLANIFICACION;
extern int QUANTUM;

#endif