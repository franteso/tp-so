#ifndef OPERACIONES_CPU_H_
#define OPERACIONES_CPU_H_

#include "utils.h"
#include "cpu_gestor.h"

extern t_log* logger_cpu;
extern t_config* config_cpu;

void ejecutar_proceso_en_cpu(int pid, int socket_kernel, int socket_memoria);
void solicitar_contexto_a_memoria(int pid, int socket_memoria);
char* solicitar_instruccion_a_memoria(int pid, int PC, int socket_memoria);

// --- DECODE + EXECUTE ---
void ejecutar_instruccion(char* instruccion);
void actualizar_program_counter(void);
uint32_t obtener_valor_registro(char* registro);
void setear_valor_registro(char* registro, uint32_t valor);

#endif
