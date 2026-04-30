#ifndef PCB_H_
#define PCB_H_

#include <stdint.h>
#include <commons/collections/list.h>

// Registros de la CPU
typedef struct {
    uint32_t AX;
    uint32_t BX;
    uint32_t CX;
    uint32_t DX;
    uint32_t PC;
} t_registro;

// Entrada de tabla de segmentos (para más adelante)
typedef struct {
    int id;
    int base;
    int limite;
} t_segmento;

// Contexto de ejecución
typedef struct {
    int pid;
    t_registro registros;
    t_list* tabla_segmentos; 
} t_contexto_ejecucion;

#endif
