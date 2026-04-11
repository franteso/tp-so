#include <sys/socket.h>
#include <netdb.h>
#include <commons/log.h>
#include <string.h>
#include <stdlib.h>

int iniciar_servidor(char *puerto)
{
    int socket_servidor;
    int err;
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;       // IPV4
    hints.ai_socktype = SOCK_STREAM; // TCP
    hints.ai_flags = AI_PASSIVE;     // Usar mi propia IP

    getaddrinfo(NULL, puerto, &hints, &servinfo);

    // Creamos el socket
    socket_servidor = socket(servinfo->ai_family,
                             servinfo->ai_socktype,
                             servinfo->ai_protocol);

    // Asociamos el socket al puerto (Bind)
    bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    // Escuchamos conexiones (Listen)
    listen(socket_servidor, SOMAXCONN);

    freeaddrinfo(servinfo);
    return socket_servidor;
}

int esperar_cliente(int socket_servidor)
{
    // Aceptamos una nueva conexión (Accept)
    int socket_cliente = accept(socket_servidor, NULL, NULL);
    return socket_cliente;
}
int crear_conexion(char *ip, char *puerto)
{   
    int errores;
    struct addrinfo hints, *servinfo;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    errores = getaddrinfo(ip, puerto, &hints, &servinfo);

    // Creamos el socket del cliente
    int socket_cliente = socket(servinfo->ai_family,
                                servinfo->ai_socktype,
                                servinfo->ai_protocol);

    // Nos conectamos al servidor (Connect)
    connect(socket_cliente, servinfo->ai_addr, servinfo->ai_addrlen);

    freeaddrinfo(servinfo);
    return socket_cliente;
}