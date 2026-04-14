#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log* logger;
extern t_config* config;

extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_kernel;
extern char* puerto_kernel;
// 👇 ¡Agregamos al Memory Stick!
extern char* ip_memory_stick;
extern char* puerto_memory_stick;

#endif /* CPU_GESTOR_H_ */