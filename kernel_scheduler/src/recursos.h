#ifndef RECURSOS_H_
#define RECURSOS_H_

#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include <stdint.h>
#include "utils.h"

typedef struct {
    t_pcb* pcb_propietario;
    t_queue* cola_bloqueados;  
    pthread_mutex_t mutex_interno; 
} t_recurso;

extern t_dictionary* tabla_recursos;
extern pthread_mutex_t mutex_tabla_recursos;

void inicializar_gestor_recursos();


void crear_recurso(char* nombre_recurso);
void lock_recurso(char* nombre_recurso, int socket_cpu);
void unlock_recurso(char* nombre_recurso, int socket_cpu);
void destruir_recurso(void* elemento);
void liberar_gestor_recursos();
void liberar_mutex_retenidos_por_pid(uint32_t pid_buscado);
#endif