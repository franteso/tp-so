#ifndef IO_GESTOR_H_
#define IO_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log* logger_io;
extern t_config* config_io;

// VARIABLES DE RED
extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_kernel;
extern char* puerto_kernel;

// VARIABLES DE OPERACIÓN DE I/O
extern char* tipo_interfaz;
extern int tiempo_unidad_trabajo;
extern char* log_level;
#endif /* IO_GESTOR_H_ */