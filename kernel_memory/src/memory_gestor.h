#ifndef MEMORY_GESTOR_H_
#define MEMORY_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// Herramientas globales
extern t_log* memory_logger;
extern t_config* memory_config;

// Variables de memory.config
extern char* PUERTO_ESCUCHA;
extern int TAM_MEMORIA;
extern int TAM_PAGINA;
extern int RETARDO_RESPUESTA;

#endif