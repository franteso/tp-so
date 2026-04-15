#include "conexiones.h"
#include "scheduler_gestor.h"      // Incluimos tu gestor para tener ip, puertos y el logger
#include "utils.h" // Incluimos las herramientas del cartero

#include <stdlib.h>

void* atender_cliente_scheduler(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    while(1) {
        // TODO: int cod_op = recibir_operacion(socket_cliente); 
        // if (cod_op == -1) break; 
        
        break; // Borrar cuando se implemente la recepción de mensajes
    }

    log_info(logger_scheduler, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}