#ifndef PCB_H
#define PCB_H

#include <stdint.h>
#include <stdlib.h>

// Definición de los 5 estados mínimos para el Checkpoint 2
typedef enum {
    NEW, 
    READY, 
    EXEC, 
    BLOCK, 
    EXIT
} t_estado;

// Contexto de Ejecución (Registros de la CPU según TP)
typedef struct {
    uint32_t PC;  // Program Counter (4 bytes)
    uint8_t AX;   // Registro Numérico (1 byte)
    uint8_t BX;   // Registro Numérico (1 byte)
    uint8_t CX;   // Registro Numérico (1 byte)
    uint8_t DX;   // Registro Numérico (1 byte)
    uint32_t EAX; // Registro Numérico (4 bytes)
    uint32_t EBX; // Registro Numérico (4 bytes)
    uint32_t ECX; // Registro Numérico (4 bytes)
    uint32_t EDX; // Registro Numérico (4 bytes)
    uint32_t SI;  // Dirección lógica de origen (4 bytes)
    uint32_t DI;  // Dirección lógica de destino (4 bytes)
} t_registros_cpu;

// Process Control Block (PCB)
typedef struct {
    uint32_t pid;
    t_estado estado;
    t_registros_cpu registros;
    char* path_script; // Guardamos la ruta del script
} t_pcb;

// Funciones públicas
t_pcb* crear_pcb(uint32_t pid, char* path_script);
void destruir_pcb(t_pcb* pcb);

#endif // PCB_H