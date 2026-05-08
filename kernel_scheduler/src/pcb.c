#include "utils.h"
#include <commons/string.h>

t_pcb* crear_pcb(uint32_t pid, char* path_script) {
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    if (nuevo_pcb == NULL) {
        return NULL; 
    }
    
    nuevo_pcb->pid = pid;
    nuevo_pcb->estado = NEW;
    nuevo_pcb->path_script = string_duplicate(path_script);
    
    // Inicializamos todos los registros de la CPU en 0
    nuevo_pcb->registros.PC = 0;
    
    nuevo_pcb->registros.AX = 0;
    nuevo_pcb->registros.BX = 0;
    nuevo_pcb->registros.CX = 0;
    nuevo_pcb->registros.DX = 0;
    
    nuevo_pcb->registros.EAX = 0;
    nuevo_pcb->registros.EBX = 0;
    nuevo_pcb->registros.ECX = 0;
    nuevo_pcb->registros.EDX = 0;
    
    nuevo_pcb->registros.SI = 0;
    nuevo_pcb->registros.DI = 0;
    
    return nuevo_pcb;
}

void destruir_pcb(t_pcb* pcb) {
    if (pcb != NULL) {
        free(pcb->path_script);
        free(pcb);
    }
}