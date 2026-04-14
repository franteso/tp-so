#ifndef SWAP_GESTOR_H_
#define SWAP_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/utils.h>

// --- HERRAMIENTAS GLOBALES ---
extern t_log* swap_logger;
extern t_config* swap_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern int RETARDO_SWAP;
extern int TAM_PAGINA;

#endif