#include "utils.h"

int iniciar_servidor(char* puerto) // Agregado el *
{
    int socket_servidor;
    struct addrinfo hints, *servinfo; // Agregado el * a servinfo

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
    // Aceptamos una nueva conexión
    int socket_cliente = accept(socket_servidor, NULL, NULL);
    return socket_cliente;
}

int crear_conexion(char* ip, char* puerto) // Agregados los *
{
    struct addrinfo hints, *servinfo;
    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo(ip, puerto, &hints, &servinfo);

    // Creamos el socket del cliente
    int socket_cliente = socket(servinfo->ai_family,
                                servinfo->ai_socktype,
                                servinfo->ai_protocol);

    // Nos conectamos al servidor (Connect)
    connect(socket_cliente, servinfo->ai_addr, servinfo->ai_addrlen);

    freeaddrinfo(servinfo);
    return socket_cliente;
}

int conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo) {
    log_info(logger, "Intentando conectar al %s en %s:%s...", modulo, ip, puerto);

    int socket = crear_conexion(ip, puerto);

    if (socket == -1) log_error(logger, "Falló la conexión con el %s.", modulo);
    else log_info(logger, "Conectado al %s (Socket: %d)", modulo, socket);

    return socket;
}