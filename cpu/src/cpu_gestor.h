#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log* logger_cpu;
extern t_config* config_cpu;

extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_scheduler;
extern char* puerto_scheduler;
// 👇 ¡Agregamos al Memory Stick!
extern char* ip_memory_stick;
extern char* puerto_memory_stick;

extern int retardo_instruccion;
extern char* log_level;


#endif /* CPU_GESTOR_H_ */