#include "utils.h"

// ─── SERVIDOR ───────────────────────────────────────────────

t_dir_fisica* traducir_direccion(t_list* tabla_segmentos, t_dir_logica logica, int tamanio) {
    for (int i = 0; i < list_size(tabla_segmentos); i++) {
        t_segmento* seg = list_get(tabla_segmentos, i);
        
        if (seg->id == logica.id_segmento) {
            // Validar Segmentation Fault
            if (logica.offset + tamanio <= seg->limite) {
                t_dir_fisica* fisica = malloc(sizeof(t_dir_fisica));
                fisica->base = seg->base;
                fisica->offset = logica.offset;
                return fisica; // Ok!
            } else {
                return NULL; // Segfault por pasarse del límite
            }
        }
    }
    return NULL; // Segfault porque el ID de segmento no existe
}
int iniciar_servidor(char* puerto) 
{
    int socket_servidor;
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags    = AI_PASSIVE;

    getaddrinfo(NULL, puerto, &hints, &servinfo);

    socket_servidor = socket(servinfo->ai_family,
                             servinfo->ai_socktype,
                             servinfo->ai_protocol);

    bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    listen(socket_servidor, SOMAXCONN);

    freeaddrinfo(servinfo);
    return socket_servidor;
}

int esperar_cliente(int socket_servidor)
{
    return accept(socket_servidor, NULL, NULL);
}

void iniciar_servidor_modulo(char* puerto, t_log* logger, char* modulo,
                              void* (*funcion_atender_cliente)(void*))
{
    int server_fd = iniciar_servidor(puerto);

    if (server_fd == -1) {
        log_error(logger, "No se pudo crear el servidor");
        return;
    }

    log_info(logger, "%s listo escuchando en el puerto %s", modulo, puerto);

    while (1) {
        int* socket_cliente = malloc(sizeof(int));
        *socket_cliente = esperar_cliente(server_fd);

        if (*socket_cliente != -1) {
            log_info(logger, "¡Se detectó una nueva conexión!");
            pthread_t hilo_cliente;
            pthread_create(&hilo_cliente, NULL, funcion_atender_cliente, socket_cliente);
            pthread_detach(hilo_cliente);
        } else {
            free(socket_cliente);
            log_error(logger, "Error al aceptar una nueva conexión");
        }
    }
}

// ─── CLIENTE ────────────────────────────────────────────────

int crear_conexion(char* ip, char* puerto)
{
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo(ip, puerto, &hints, &servinfo);

    int socket_cliente = socket(servinfo->ai_family,
                                servinfo->ai_socktype,
                                servinfo->ai_protocol);
    if (socket_cliente == -1) {
        freeaddrinfo(servinfo);
        return -1;
    }

    int err = connect(socket_cliente, servinfo->ai_addr, servinfo->ai_addrlen);
    freeaddrinfo(servinfo);

    if (err == -1) {
        close(socket_cliente);
        return -1;
    }

    return socket_cliente;
}

int conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo)
{
    log_info(logger, "Intentando conectar al %s en %s:%s...", modulo, ip, puerto);

    int socket = crear_conexion(ip, puerto);

    if (socket == -1)
        log_error(logger, "Falló la conexión con el %s.", modulo);
    else
        log_info(logger, "Conectado al %s (Socket: %d)", modulo, socket);

    return socket;
}

// ─── PAQUETES ───────────────────────────────────────────────

t_paquete* crear_paquete(void)
{
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer    = malloc(sizeof(t_buffer));
    paquete->buffer->stream = NULL;
    paquete->buffer->size   = 0;
    return paquete;
}

void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
    paquete->buffer->stream = realloc(paquete->buffer->stream,
                                      paquete->buffer->size + tamanio + sizeof(int));
    memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
    memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);
    paquete->buffer->size += tamanio + sizeof(int);
}

static void* serializar_paquete(t_paquete* paquete, int bytes)
{
    void* a_enviar = malloc(bytes);
    int   offset   = 0;

    memcpy(a_enviar + offset, &paquete->codigo_operacion, sizeof(int));
    offset += sizeof(int);
    memcpy(a_enviar + offset, &paquete->buffer->size, sizeof(int));
    offset += sizeof(int);
    memcpy(a_enviar + offset, paquete->buffer->stream, paquete->buffer->size);

    return a_enviar;
}

void enviar_paquete(t_paquete* paquete, int socket_cliente)
{
    int   bytes     = paquete->buffer->size + 2 * sizeof(int);
    void* a_enviar  = serializar_paquete(paquete, bytes);
    send(socket_cliente, a_enviar, bytes, 0);
    free(a_enviar);
}

void eliminar_paquete(t_paquete* paquete)
{
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = MENSAJE;
    agregar_a_paquete(paquete, mensaje, strlen(mensaje) + 1);
    enviar_paquete(paquete, socket_cliente);
    eliminar_paquete(paquete);
}

// ─── RECEPCIÓN ──────────────────────────────────────────────

void* recibir_buffer(int* size, int socket_cliente)
{
    recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
    void* buffer = malloc(*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);
    return buffer;
}

t_list* recibir_paquete(int socket_cliente)
{
    int   size         = 0;
    int   desplazamiento = 0;
    void* buffer;
    t_list* valores    = list_create();
    int tamanio;

    buffer = recibir_buffer(&size, socket_cliente);

    while (desplazamiento < size) {
        memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);
        char* valor = malloc(tamanio);
        memcpy(valor, buffer + desplazamiento, tamanio);
        desplazamiento += tamanio;
        list_add(valores, valor);
    }

    free(buffer);
    return valores;
}

void recibir_mensaje(int socket_cliente)
{
    int size;
    void* buffer = recibir_buffer(&size, socket_cliente);
    free(buffer);
}

int recibir_operacion(int socket_cliente)
{
    int cod_op;
    if (recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
        return cod_op;
    else {
        close(socket_cliente);
        return -1;
    }
}