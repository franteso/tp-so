#ifndef CONEXIONES_H_
#define CONEXIONES_H_

void* atender_cliente_memory_stick(void* arg);
void* atender_kernel_memory(void* arg);
void inicializar_gestor(char* path_config);

#endif