#ifndef PCB_H_
#define PCB_H_

#include <stdint.h>
#include <commons/collections/list.h>

typedef enum {
    NEW, 
    READY, 
    EXEC, 
    BLOCK, 
    EXIT,
    SUSP_BLOCK,
    SUSP_READY
} t_estado;

// Registros de la CPU
typedef struct {
    uint32_t PC;                 //Program Counter, indica la próxima instrucción a ejecutar
    uint8_t  AX, BX, CX, DX;     //Registro Numérico de propósito general
    uint32_t EAX, EBX, ECX, EDX; //Registro Numérico de propósito general
    uint32_t SI;                 //contiene la dirección lógica origen
    uint32_t DI;                 //contiene la dirección lógica destino
} t_registro;

// Process Control Block (PCB)
typedef struct {
    uint32_t pid;
    t_estado estado;
    t_registro registros;
    char* path_script; 
    uint32_t prioridad;
    uint32_t prioridad_original;
    uint32_t id_rafaga;
} t_pcb;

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

typedef struct {
    int id_segmento;
    int offset;
} t_dir_logica;
typedef struct {
    int base;
    int offset;
} t_dir_fisica;

#endif
