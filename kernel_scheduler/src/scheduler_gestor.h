#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>


// VARIABLES GLOBALES 

extern t_log* logger_scheduler;
extern t_config* config_scheduler;

// VARIABLES GLOBALES DE CONFIGURACIÓN

extern char* PUERTO_ESCUCHA;
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;

extern int QUANTUM;
extern char* LOG_LEVEL;
extern char* PLANIFICATION_ALGORITHM;
extern char** QUEUES_ALGORITHMS;     // ¡Ojo! Es char** (Puntero a puntero / Array de strings)
extern int RR_QUANTUM;
extern char* QUEUE_PREEMPTION;       // Lo podés leer como string y después evaluarlo
extern int SUSPENSION_TIMEOUT;

void* atender_cliente_scheduler(void* arg);
void inicializar_gestor(char* path_config);


#endif 