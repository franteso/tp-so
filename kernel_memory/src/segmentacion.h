
#ifndef SEGMENT_H_
#define SEGMENT_H_

#include "memory_gestor.h"
#include <string.h>

bool comparar_huecos_por_base_minimo(void* a, void* b);
void liberar_hueco(int base, int tamanio);
void consolidar_huecos(t_list* lista);
int  buscar_hueco(int tamanio_requerido, char* algoritmo);
void asignar_segmento(int pid, int tamanio, int id, char* algoritmo);
void eliminar_segmento(t_list* content, int socket);
bool cmpid(void* a);
#endif