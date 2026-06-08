#ifndef CPU_GESTOR_H_
#define CPU_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>
#include <semaphore.h>
#include <pthread.h>
#include "utils.h"
#include "pcb.h"

extern t_log* logger_cpu;
extern t_config* config_cpu;

extern int socket_memoria;
extern int socket_kernel;
 

extern char* log_level;

extern int pid_a_ejecutar;            
extern int hay_interrupcion;          
extern int motivo_interrupcion;       

extern sem_t hay_trabajo;               
extern pthread_mutex_t mutex_interrupcion; 

extern t_registro registros_cpu;
extern t_list* tabla_segmentos;
extern int segment_max_size;

extern int motivo_salida;           
extern char* parametros_syscall[3]; 
extern int cant_parametros;        

#endif 