#ifndef OP_KM_H_
#define OP_KM_H_

#include "memory_gestor.h"

void op_fetch_instruccion(t_list* paquete, int socket_cliente);
void op_leer_memoria(t_list* paquete, int socket_cliente);
void op_escribir_memoria(t_list* paquete, int socket_cliente);
int agregar_memoria(int sizeM, int socket_cliente, char* ip, char* puerto);
void crear_segmento(t_list* paquete, int socket_cliente);
void compactar(int socket_cliente);
void suspender_proceso(t_list* contenido, int socket);
void dessuspender_proceso(t_list* contendido, int socket_client);
void op_enviar_contexto(t_list* paquete,int socket);
void op_actualizar_contexto(t_list* paquete, int socket_cliente);

#endif
