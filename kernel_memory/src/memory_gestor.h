#ifndef MEMORY_GESTOR_H_
#define MEMORY_GESTOR_H_

// --- INCLUDES GLOBALES ---
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/utils.h>

// --- HERRAMIENTAS GLOBALES ---
extern t_log* memory_logger;
extern t_config* memory_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* PUERTO_ESCUCHA;
extern int TAM_MEMORIA;
extern int TAM_PAGINA;
extern int RETARDO_RESPUESTA;

#endif