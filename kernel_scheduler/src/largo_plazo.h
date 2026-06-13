#ifndef LARGO_PLAZO_H_
#define LARGO_PLAZO_H_

#include <stdint.h>
#include <pthread.h>


extern uint32_t generador_pid;

void inicializar_proceso_inicial(char* path_script, uint32_t prioridad);

// Hilo infinito que mueve procesos de NEW a READY.
//Se comunica con Memoria para inicializar las estructuras.
void* hilo_planificador_largo_plazo(void* arg);

#endif /* LARGO_PLAZO_H_ */