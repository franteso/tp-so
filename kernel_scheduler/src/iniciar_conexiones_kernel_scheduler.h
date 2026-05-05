#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <stdint.h>
#include <pthread.h>

// Variable global para asignar PIDs autoincrementales
extern uint32_t generador_pid;

// // Inicia el servidor del Scheduler para escuchar a la CPU y a I/O
void* atender_cliente_scheduler(void* arg);
void inicializar_gestor(char* path_config);

void inicializar_proceso_inicial(char* path_script);
void* hilo_planificador_largo_plazo(void* arg);

#endif 