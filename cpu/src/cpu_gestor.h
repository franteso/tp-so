#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// Herramientas globales
extern t_log* cpu_logger;
extern t_config* cpu_config;

// Variables de cpu.config
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_SCHEDULER;
extern char* PUERTO_SCHEDULER;
extern int RETARDO_INSTRUCCION;

#endif