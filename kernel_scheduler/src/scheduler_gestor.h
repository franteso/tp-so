#ifndef SCHEDULER_GESTOR_H_
#define SCHEDULER_GESTOR_H_

#include <commons/log.h>
#include <commons/config.h>

// ---------------- VARIABLES GLOBALES ----------------
extern t_log* scheduler_logger;
extern t_config* scheduler_config;

// ---------------- VARIABLES DE RED (Agregadas por ustedes) ----------------
extern char* PUERTO_ESCUCHA;          // Para que se conecten CPUs y las IO
extern char* IP_KERNEL_MEMORY;        // Para ir a conectarse a la Memoria
extern char* PUERTO_KERNEL_MEMORY;

// ---------------- VARIABLES DEL ENUNCIADO ----------------
extern char* LOG_LEVEL;
extern char* PLANIFICATION_ALGORITHM;
// extern char** QUEUES_ALGORITHMS;   // Las listas (arrays) se pueden manejar después
extern int RR_QUANTUM;
extern char* QUEUE_PREEMPTION;
extern int SUSPENSION_TIMEOUT;

#endif