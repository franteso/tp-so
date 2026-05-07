#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <stdint.h>
#include <pthread.h>
#include "utils.h" 

// // Inicia el servidor del Scheduler para escuchar a la CPU y a I/O
void* atender_cliente_scheduler(void* arg);
void inicializar_gestor(char* path_config);

// Función auxiliar para procesar el bloqueo
void procesar_bloqueo_io(int socket_cpu, op_code motivo_io);
void procesar_fin_proceso(int socket_cpu);
#endif 