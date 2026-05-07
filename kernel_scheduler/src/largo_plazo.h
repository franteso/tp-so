#ifndef LARGO_PLAZO_H_
#define LARGO_PLAZO_H_

#include <stdint.h>
#include <pthread.h>

// Variable global para asignar PIDs autoincrementales
extern uint32_t generador_pid;

// ─── FUNCIONES DEL PLANIFICADOR DE LARGO PLAZO ───

// Crea el PCB inicial y lo encola en NEW.
void inicializar_proceso_inicial(char* path_script);

// Hilo infinito que mueve procesos de NEW a READY.
//Se comunica con Memoria para inicializar las estructuras.
void* hilo_planificador_largo_plazo(void* arg);

#endif /* LARGO_PLAZO_H_ */