#ifndef IO_GESTOR_H_
#define IO_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log*    logger_io;
extern t_config* config;

// RED
extern char* ip_scheduler;
extern char* puerto_scheduler;

// OPERACIÓN
extern char* tipo_io;
extern char* log_level;

#endif