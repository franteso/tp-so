#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>


// VARIABLES GLOBALES 

extern t_log* logger_scheduler;
extern t_config* config_scheduler;

// VARIABLES GLOBALES DE CONFIGURACIÓN

extern char* puerto_escucha;
extern char* ip_memoria;
extern char* puerto_memoria;
extern char* algoritmo_planificacion;
extern int quantum;

#endif 