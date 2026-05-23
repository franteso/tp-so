#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// VARIABLES GLOBALES 

extern t_log* logger_scheduler;
extern t_config* config_scheduler;

// RED Y SINCRONIZACIÓN
extern int socket_memoria;
extern pthread_mutex_t mutex_socket_memoria;

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;

// VARIABLES GLOBALES DE CONFIGURACIÓN

extern char* puerto_escucha;
extern char* ip_memoria;
extern char* puerto_memoria;

extern int quantum;
extern char* log_level;
extern char* planification_algorithm;
extern char** queues_algorithms;     // ¡Ojo! Es char (Puntero a puntero / Array de strings)
extern int rr_quantum;
extern char* queue_preemption;       // Lo podés leer como string y después evaluarlo
extern int suspension_timeout;


#endif 