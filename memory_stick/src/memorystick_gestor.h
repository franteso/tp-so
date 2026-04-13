#ifndef MEMORYSTICK_GESTOR_H_
#define MEMORYSTICK_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// Herramientas globales
extern t_log* memorystick_logger;
extern t_config* memorystick_config;

// Variables de memorystick.config
extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern int RETARDO_ACCESO;
extern int BLOCK_SIZE;

#endif