#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>
#include "pcb.h"

extern t_log* logger_cpu;
extern t_config* config_cpu;

extern char* id_cpu;

extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_scheduler;
extern char* puerto_scheduler;

extern int retardo_instruccion;
extern char* log_level;

extern int socket_memoria;
extern int socket_scheduler;

extern t_contexto_ejecucion* contexto_actual;

#endif 