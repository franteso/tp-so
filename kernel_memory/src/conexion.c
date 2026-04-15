#include "conexion.h"

void* atender_cliente_memoria(void* arg) {
    // Extraemos el socket y liberamos la memoria que pedimos en el while
    int socket_cliente = *(int*)arg;
    free(arg);

    log_info(memory_logger, "Atendiendo a un nuevo cliente en el socket %d", socket_cliente);


    return NULL;
}