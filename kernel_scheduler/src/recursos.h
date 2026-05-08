#ifndef RECURSOS_H_
#define RECURSOS_H_

#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <pthread.h>
#include <stdint.h>
#include "utils.h"

// ESTA ES LA ESTRUCTURA QUE NO ESTÁ ENCONTRANDO EL COMPILADOR
typedef struct {
    int pid_propietario;       
    t_queue* cola_bloqueados;  
    pthread_mutex_t mutex_interno; 
} t_recurso;

// Inicializa el diccionario global de recursos
void inicializar_gestor_recursos();

// Operaciones que va a pedir la CPU
void crear_recurso(char* nombre_recurso);
void lock_recurso(char* nombre_recurso, int socket_cpu);
void unlock_recurso(char* nombre_recurso, int socket_cpu);
void destruir_recurso(void* elemento);
void liberar_gestor_recursos();
#endif /* RECURSOS_H_ */