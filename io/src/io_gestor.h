#ifndef IO_GESTOR_H_
#define IO_GESTOR_H_

// --- INCLUDES GLOBALES 
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <utils/utils.h>

// --- HERRAMIENTAS GLOBALES ---
extern t_log* io_logger;
extern t_config* io_config;

// --- VARIABLES DE CONFIGURACIÓN ---
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_SCHEDULER;
extern char* PUERTO_SCHEDULER;
extern char* TIPO_INTERFAZ;
extern int TIEMPO_UNIDAD_TRABAJO;

#endif