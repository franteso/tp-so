#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>


extern t_log* logger_scheduler;
extern t_config* config_scheduler;

extern int socket_memoria;
extern int socket_memoria_eventos;
extern pthread_mutex_t mutex_socket_memoria;

extern int socket_io_sleep;
extern int socket_io_stdin;
extern int socket_io_stdout;

extern char* puerto_escucha;
extern char* ip_memoria;
extern char* puerto_memoria;

extern int quantum;
extern char* log_level;
extern char* planification_algorithm;
extern char** queues_algorithms;    
extern int rr_quantum;
extern char* queue_preemption;
extern int suspension_timeout;


#endif 