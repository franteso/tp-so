#ifndef MEMORY_STICK_GESTOR_H_
#define MEMORY_STICK_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log* logger_stick;
extern t_config* config_stick;

extern char* puerto_escucha;
// Agregamos las variables para ser clientes de la Memoria
extern char* ip_memoria;
extern char* puerto_memoria;

extern int retardo_acceso;
extern int block_size;
extern char* log_level;
extern int memory_delay;

#endif 