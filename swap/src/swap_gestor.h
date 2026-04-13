#ifndef SWAP_GESTOR_H_
#define SWAP_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// Herramientas globales
extern t_log* swap_logger;
extern t_config* swap_config;

// Variables de swap.config 
extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern int RETARDO_SWAP;
extern int TAM_PAGINA;

#endif