#ifndef CORTO_PLAZO_H_
#define CORTO_PLAZO_H_

#include <stdint.h>
#include <pthread.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/queue.h>
#include <semaphore.h>
#include "pcb.h"

extern t_dictionary* cpus_ocupadas;
extern pthread_mutex_t mutex_cpus_ocupadas;
// Inicializa las estructuras del corto plazo (diccionario y cola de cpus)
void inicializar_corto_plazo();

// hilo principal que va a estar corriendo el dispatcher
void* hilo_planificador_corto_plazo(void* arg);

// Funciones para que "iniciar_conexiones" nos avise del estado de las CPUs
void registrar_cpu_libre(int socket_cpu);
t_pcb* obtener_pcb_por_socket(int socket_cpu);

void evaluar_desalojo(t_pcb* pcb_nuevo);

#endif /* CORTO_PLAZO_H_ */