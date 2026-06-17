
#ifndef SEGMENT_H_
#define SEGMENT_H_

#include "memory_gestor.h"
#include <string.h>

bool comparar_huecos_por_base_minimo(void* a, void* b);
void liberar_hueco(int base, int tamanio);
void consolidar_huecos(t_list* lista);
int  buscar_hueco(int tamanio_requerido, char* algoritmo);
int  asignar_segmento(int pid, int tamanio, int id, char* algoritmo);
void eliminar_segmento(t_list* content, int socket);
int compactacion();
int calcular_tamanio();
int mmu_traducir(uint32_t dir_logica_cruda, int tamanio, t_list* tabla_segmentos, t_dir_fisica* dir_fisica);
void enviar_paquete_scheduler(t_paquete* paquete);
#endif