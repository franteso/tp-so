#ifndef OP_KM_H_
#define OP_KM_H_

#include "memory_gestor.h"

void op_crear_proceso(t_list* paquete, int socket_cliente);
void op_fetch_instruccion(t_list* paquete, int socket_cliente);
void op_leer_memoria(t_list* paquete, int socket_cliente);
void op_escribir_memoria(t_list* paquete, int socket_cliente);
void agregar_memoria(t_list* paquete, int socket_cliente);
void crear_segmento(t_list* paquete, int socket_cliente);
void compactar(int socket_cliente);
void finalizar_proceso ( t_list* contenido , int socket);
void suspender_proceso(t_list* contenido, int socket);
void dessuspender_proceso(t_list* contendido, int socket_client);
void iniciar_conexion_swap(t_list* contenido,int socket);
#endif
