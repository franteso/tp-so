#ifndef UTILSH
#define UTILSH

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/config.h>
#include <string.h>

int iniciar_servidor(char* puerto);
int esperar_cliente(int socket_servidor);
int crear_conexion(char* ip, char* puerto);
int conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo);
// int iniciar_servidor_modulo(char* puerto, t_log* logger, char* modulo);

#endif