#ifndef COLAS_ESTADOS_H
#define COLAS_ESTADOS_H

#include <pthread.h>
#include <semaphore.h>
#include <commons/collections/queue.h>
#include "pcb.h"

// Colas del sistema
extern t_queue* cola_new;
extern t_queue* cola_ready;
extern t_queue* cola_block_generica;

// Mutex para proteger cada cola
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_block_generica;

// Semáforos contadores para los planificadores
extern sem_t sem_procesos_new;   
extern sem_t sem_procesos_ready; 

// Funciones de Inicialización/Destrucción
void inicializar_colas();
void destruir_colas();

// --- WRAPPERS SEGUROS (THREAD-SAFE) ---
void encolar_en_new(t_pcb* pcb);
t_pcb* desencolar_de_new();

void encolar_en_ready(t_pcb* pcb);
t_pcb* desencolar_de_ready();

// Función auxiliar
const char* estado_a_string(t_estado estado);

#endif // COLAS_ESTADOS_H