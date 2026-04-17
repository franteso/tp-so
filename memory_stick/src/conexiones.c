#include "conexiones.h"
#include "memorystick_gestor.h"
#include "utils.h" 

void* atender_cliente_memory_stick(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_stick, "Atendiendo nuevo cliente (CPU) en el socket: %d", socket_cliente);

    while(1) {
        // Acá el Memory Stick recibirá peticiones de LECTURA/ESCRITURA de la CPU
        break; 
    }

    log_info(logger_stick, "Finalizando atención del cliente en socket %d", socket_cliente);
    // close(socket_cliente);
    return NULL;
}