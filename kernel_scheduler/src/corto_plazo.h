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

void inicializar_corto_plazo();

void activar_pausa_compactacion();
void desactivar_pausa_compactacion();
void* hilo_planificador_corto_plazo(void* arg);
void registrar_cpu_libre(int socket_cpu);
t_pcb* obtener_pcb_por_socket(int socket_cpu);

void evaluar_desalojo(t_pcb* pcb_nuevo);

#endif /* CORTO_PLAZO_H_ */