#ifndef com_SS_
#define com_SS_

#include "memory_gestor.h"

t_segmento* pedir_segmento_stick(t_list* segmentos,int id_seg);
void mandar_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento);
void pedir_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento);
void mandar_segmento_stick(t_segmento* segmento);
void iniciar_conexion_swap(t_list* contenido, int socket);

#endif