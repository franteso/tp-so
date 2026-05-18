#ifndef SWAP_GESTOR_H_
#define SWAP_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

extern t_log*    logger_swap;
extern t_config* config_swap;

extern char* puerto_escucha;
extern char* ip_memoria;
extern char* puerto_memoria;

extern char* log_level;
extern char* file_path;
extern int   file_size;
extern int   block_size;

#endif 