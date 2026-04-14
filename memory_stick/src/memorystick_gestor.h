#ifndef MEMORY_STICK_GESTOR_H_
#define MEMORY_STICK_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log* logger;
extern t_config* config;

extern char* puerto_escucha;
// 👇 Agregamos las variables para ser clientes de la Memoria
extern char* ip_memoria;
extern char* puerto_memoria;

#endif /* MEMORY_STICK_GESTOR_H_ */