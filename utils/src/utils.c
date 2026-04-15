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

int crear_conexion(char* ip, char* puerto)
{
    struct addrinfo hints, *servinfo;
    
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo(ip, puerto, &hints, &servinfo);

    // 1. Creamos el socket del cliente
    int socket_cliente = socket(servinfo->ai_family,
                                servinfo->ai_socktype,
                                servinfo->ai_protocol);

    // Validación de seguridad: si falló la creación del socket, salimos
    if (socket_cliente == -1) {
        freeaddrinfo(servinfo);
        return -1;
    }

    // 2. Nos conectamos al servidor (Connect) y GUARDAMOS el resultado
    int err = connect(socket_cliente, servinfo->ai_addr, servinfo->ai_addrlen);

    freeaddrinfo(servinfo); // Ya podemos liberar servinfo

    // 3. Verificamos si la conexión falló
    if (err == -1) {
        // MUY IMPORTANTE: Cerramos el socket creado para evitar fugas (memory leaks de file descriptors)
        close(socket_cliente);
        return -1; // Le avisamos a la función de arriba que falló
    }

    // Si llegamos acá, la conexión fue un éxito
    return socket_cliente;
}

int conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo) {
    log_info(logger, "Intentando conectar al %s en %s:%s...", modulo, ip, puerto);

    int socket = crear_conexion(ip, puerto);

    if (socket == -1) log_error(logger, "Falló la conexión con el %s.", modulo);
    else log_info(logger, "Conectado al %s (Socket: %d)", modulo, socket);

    return socket;
}

int iniciar_servidor_modulo(char* puerto, t_log* logger, char* modulo, void* (*funcion_atender_cliente)(void*)){
    int server_fd = iniciar_servidor(puerto);
    
    if (server_fd == -1) {
        log_error(logger, "No se pudo crear el servidor");
        return;
    }

    log_info(logger, "%s listo escuchando en el puerto %s", puerto, modulo);

    while(1) {
        // Se genera memoria dinamica en el socket para que 
        // No se sobreescriban entre si
        int* socket_cliente = malloc(sizeof(int));
        
        // El programa espera a que alguien se conecte
        *socket_cliente = esperar_cliente(server_fd); 

        if (*socket_cliente != -1) {
            log_info(logger, "¡Se detectó una nueva conexión!");
            
            // Creamos un hilo exclusivo para el cliente
            pthread_t hilo_cliente;
            pthread_create(&hilo_cliente, NULL, funcion_atender_cliente, socket_cliente);
            
            // Para que el hilo se limpie solo cuando termine
            pthread_detach(hilo_cliente); 
        } else {
            // Si hubo un error en accept(), liberamos la memoria 
            free(socket_cliente);
            log_error(logger, "Error al aceptar una nueva conexión");
        }
    }
}