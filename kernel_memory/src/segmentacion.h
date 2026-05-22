
#ifndef SEGMENT_H_
#define SEGMENT_H_

#include "memory_gestor.h"

bool comparar_huecos_por_base(void* a, void* b);
void liberar_hueco(int base, int tamanio);
void consolidar_huecos(t_list* lista);

#endif