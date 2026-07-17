#include "utils.h"
#include <commons/string.h>

t_pcb* crear_pcb(uint32_t pid, char* path_script,uint32_t prioridad_inicial) {
    t_pcb* nuevo_pcb = malloc(sizeof(t_pcb));
    if (nuevo_pcb == NULL) {
        return NULL; 
    }
    
    nuevo_pcb->pid = pid;
    nuevo_pcb->estado = NEW;
    nuevo_pcb->path_script = string_duplicate(path_script);
    nuevo_pcb->prioridad = prioridad_inicial;
    nuevo_pcb->prioridad_original = prioridad_inicial;
    nuevo_pcb->id_rafaga = 0;
    nuevo_pcb->id_bloqueo = 0;
    memset(&(nuevo_pcb->registros), 0, sizeof(t_registro));
    
    return nuevo_pcb;
}

void destruir_pcb(t_pcb* pcb) {
    if (pcb != NULL) {
        free(pcb->path_script);
        free(pcb);
    }
}