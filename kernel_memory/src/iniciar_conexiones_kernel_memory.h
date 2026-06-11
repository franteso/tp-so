#ifndef CONEXIONES_MEMORY_H_
#define CONEXIONES_MEMORY_H_

#include "memory_gestor.h"

void* atender_cliente_memoria(void* arg);
void inicializar_gestor(char* path_config);

void atender_scheduler(int socket);
void atender_cpu(int socket);
void atender_stick(int socket);

void enviar_paquete_scheduler(t_paquete* paquete);
void enviar_paquete_eventos_scheduler(t_paquete* paquete);

#endif 