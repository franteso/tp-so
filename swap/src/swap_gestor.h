#ifndef SWAP_GESTOR_H_
#define SWAP_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// ESTRUCTURAS BÁSICAS
extern t_log* logger_swap;
extern t_config* config_swap;

// VARIABLES DE RED
extern char* puerto_escucha;
extern char* ip_memoria;
extern char* puerto_memoria;

// VARIABLES DE OPERACIÓN DEL SWAP
extern int retardo_swap;
extern int tam_pagina;
extern char* log_level; 
extern char* swap_file_path;
extern int swap_file_size;
extern int block_size;

#endif