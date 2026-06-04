#ifndef com_SS_
#define com_SS_

#include "memory_gestor.h"

void* pedir_segmento_stick(t_segmento* segmento);
void mandar_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento, t_list* bloques_elegidos);
void pedir_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento);
void mandar_segmento_stick(t_segmento* segmento,void* data);
void iniciar_conexion_swap(t_list* contenido, int socket);

#endif