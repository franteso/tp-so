#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <stdint.h>
#include <pthread.h>
#include "utils.h" 

void* atender_cliente_scheduler(void* arg);
void inicializar_gestor(char* path_config);

void* escuchar_eventos_memoria(void* arg);
void procesar_bloqueo_io(int socket_cpu, op_code motivo_io);
void procesar_fin_proceso(int socket_cpu, char* motivo);
void interrumpir_cpus_por_compactacion(int socket_cpu_excluida);
void devolver_proceso_a_cpu(t_pcb* pcb, int socket_cpu);
int intentar_dessuspender_con_compactacion(uint32_t pid, int socket_excluido);
#endif 