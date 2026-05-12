#ifndef OPERACIONES_CPU_H_
#define OPERACIONES_CPU_H_

#include "utils.h"
#include <stdint.h>

extern t_log* logger_cpu;
<<<<<<< HEAD
=======
extern t_contexto_ejecucion* contexto_actual;
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))
extern t_config* config_cpu;

void ejecutar_proceso_en_cpu(int pid, int socket_kernel, int socket_memoria);
void solicitar_contexto_a_memoria(int pid, int socket_memoria);
char* solicitar_instruccion_a_memoria(int pid, int PC, int socket_memoria);

void ejecutar_instruccion(char* instruccion);
void actualizar_program_counter(void);
<<<<<<< HEAD
uint32_t obtener_valor_registro(char* registro);
void setear_valor_registro(char* registro, uint32_t valor);
=======
char* solicitar_instruccion_a_memoria(int pid, int PC, int socket_memoria);
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))

#endif