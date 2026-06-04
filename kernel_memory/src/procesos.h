#ifndef PROCESOS_H_
#define PROCESOS_H_

#include "memory_gestor.h"

void op_crear_proceso(t_list* paquete, int socket_cliente);
void finalizar_proceso(t_list* contenido, int socket);

#endif
