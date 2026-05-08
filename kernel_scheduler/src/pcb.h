#ifndef PCB_H
#define PCB_H

#include <stdint.h>
#include <stdlib.h>

t_pcb* crear_pcb(uint32_t pid, char* path_script);
void destruir_pcb(t_pcb* pcb);

#endif