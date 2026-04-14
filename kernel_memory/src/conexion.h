#ifndef CONEXIONES_MEMORY_H_
#define CONEXIONES_MEMORY_H_

#include "memory_gestor.h"
#include <pthread.h>

void iniciar_servidor_memoria(void);
void* atender_cliente_memoria(void* arg);

#endif