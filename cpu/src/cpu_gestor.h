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
extern char* ip_memoria;
extern char* puerto_memoria;
extern char* ip_scheduler;
extern char* puerto_scheduler;
extern char* log_level;
typedef struct {
    int socket;
    int base;
    int tamanio;
} t_stick_cpu;

extern int socket_memoria;
extern int socket_kernel;
extern char* id_cpu;

extern char* log_level;

extern int pid_a_ejecutar;            
extern int hay_interrupcion;          
extern int motivo_interrupcion;       

extern sem_t hay_trabajo;               
extern pthread_mutex_t mutex_interrupcion; 

extern t_registro registros_cpu;
extern t_list* tabla_segmentos;
extern int segment_max_size;

extern t_list* sticks_conocidos;
extern pthread_mutex_t mutex_sticks_conocidos;

extern sem_t sem_respuesta_memoria;
extern sem_t sem_respuesta_instruccion;
extern sem_t sem_respuesta_contexto;

extern int motivo_salida;           
extern char* parametros_syscall[3]; 
extern int cant_parametros;    

extern char* instruccion_recibida;

extern t_list* sticks_conocidos;

#endif 