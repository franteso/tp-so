#ifndef OPERACIONES_CPU_H_
#define OPERACIONES_CPU_H_

#include "utils.h"
#include "cpu_gestor.h"

// Ciclo de instrucción
void  ejecutar_proceso_en_cpu(void);
char* fetch_instruccion(int pid, uint32_t pc);
int   decode_execute(char* instruccion);
int   check_interrupt(void);
void  devolver_proceso(int pid, int motivo);
void  inicializar_registros(void);

#endif
