#ifndef OPERACIONES_CPU_H_
#define OPERACIONES_CPU_H_

#include "utils.h"
#include "cpu_gestor.h"

// Ciclo de instrucción
int   ejecutar_proceso_en_cpu(int pid);
char* fetch_instruccion(int pid, uint32_t pc);
int   decode_execute(char* instruccion);
int   check_interrupt(void);
void  devolver_proceso(int pid, int motivo);
void  inicializar_registros(void);

// Helpers de registros
void     escribir_registro(char* nombre, uint32_t valor);
uint32_t leer_registro(char* nombre);

#endif
