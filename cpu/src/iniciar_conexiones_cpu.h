#ifndef CONEXIONES_H_
#define CONEXIONES_H_


void inicializar_gestor(char* config_path);
void* listen_scheduler(void* socket_kernel);
void* listen_memoria(void* arg);
#endif 