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
extern char* ip_memory_stick;
extern char* puerto_memory_stick;

extern int socket_memoria;
extern int socket_kernel;
extern int socket_memory_stick; 

extern int retardo_instruccion;
extern char* log_level;

extern int pid_a_ejecutar;            
extern int hay_interrupcion;          
extern int motivo_interrupcion;       
extern sem_t hay_trabajo;               
extern pthread_mutex_t mutex_interrupcion; 

extern t_registro registros_cpu;
extern int motivo_salida;           // op_code que indica por qué salió del ciclo
extern char* parametros_syscall[3]; // parámetros de la syscall (máx 3)
extern int cant_parametros;         // cuántos parámetros tiene la syscall

#endif 