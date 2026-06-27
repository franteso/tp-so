#ifndef LARGO_PLAZO_H_
#define LARGO_PLAZO_H_

#include <stdint.h>
#include <pthread.h>


extern uint32_t generador_pid;

void inicializar_proceso_inicial(char* path_script, uint32_t prioridad);


void* hilo_planificador_largo_plazo(void* arg);

#endif 