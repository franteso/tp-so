#ifndef COLAS_ESTADOS_H
#define COLAS_ESTADOS_H

#include <pthread.h>
#include <semaphore.h>
#include <commons/collections/queue.h>
#include "utils.h"

// Colas del sistema
extern t_queue* cola_new;
extern t_queue* cola_ready;

// Colas de Bloqueados por Dispositivo
extern t_queue* cola_block_sleep;
extern t_queue* cola_block_stdin;
extern t_queue* cola_block_stdout;

// Mutex para proteger cada cola
extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;

// Mutex para las Colas de Bloqueados
extern pthread_mutex_t mutex_block_sleep;
extern pthread_mutex_t mutex_block_stdin;
extern pthread_mutex_t mutex_block_stdout;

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

// Funciones de encolado BLOCK
void encolar_en_block_sleep(t_pcb* pcb);
void encolar_en_block_stdin(t_pcb* pcb);
void encolar_en_block_stdout(t_pcb* pcb);
// Función auxiliar
const char* estado_a_string(t_estado estado);

t_pcb* desencolar_de_block_por_pid(uint32_t pid);

#endif // COLAS_ESTADOS_H