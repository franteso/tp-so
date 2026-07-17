#ifndef COLAS_ESTADOS_H
#define COLAS_ESTADOS_H

#include <pthread.h>
#include <semaphore.h>
#include <commons/collections/queue.h>
#include "utils.h"


extern t_queue* cola_new;
extern t_queue** colas_ready_multinivel; // Array dinámico de colas
extern int cantidad_niveles_prioridad;

extern t_queue* cola_block_sleep;
extern t_queue* cola_block_stdin;
extern t_queue* cola_block_stdout;
extern t_queue* cola_susp_block;
extern t_queue* cola_susp_ready;

extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;

extern pthread_mutex_t mutex_block_sleep;
extern pthread_mutex_t mutex_block_stdin;
extern pthread_mutex_t mutex_block_stdout;
extern pthread_mutex_t mutex_susp_block;
extern pthread_mutex_t mutex_susp_ready;

extern sem_t sem_procesos_new;   
extern sem_t sem_procesos_ready; 

void inicializar_colas();
void destruir_colas();

void encolar_en_new(t_pcb* pcb);
t_pcb* desencolar_de_new();

void encolar_en_ready(t_pcb* pcb);
void encolar_al_principio_ready(t_pcb* pcb);
t_pcb* desencolar_de_ready();

void encolar_en_block_sleep(t_pcb* pcb);
void encolar_en_block_stdin(t_pcb* pcb);
void encolar_en_block_stdout(t_pcb* pcb);

void encolar_en_susp_block(t_pcb* pcb);
void encolar_en_susp_ready(t_pcb* pcb);
t_pcb* desencolar_de_susp_ready();

const char* estado_a_string(t_estado estado);

t_pcb* desencolar_de_block_por_pid(uint32_t pid);
t_pcb* desencolar_de_block_por_pid_y_bloqueo(uint32_t pid, uint32_t id_bloqueo);
t_pcb* desencolar_de_susp_block_por_pid(uint32_t pid);
void reubicar_en_ready(t_pcb* pcb, uint32_t prioridad_vieja);
#endif 