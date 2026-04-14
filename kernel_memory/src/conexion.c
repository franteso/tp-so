#include "conexion.h"

void* atender_cliente_memoria(void* arg) {
    // Extraemos el socket y liberamos la memoria que pedimos en el while
    int socket_cliente = *(int*)arg;
    free(arg);

    log_info(memory_logger, "Atendiendo a un nuevo cliente en el socket %d", socket_cliente);


    return NULL;
}


void iniciar_servidor_memoria(void) {
    

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA);
    
    if (server_fd == -1) {
        log_error(memory_logger, "No se pudo crear el servidor");
        return;
    }

    log_info(memory_logger, "Kernel Memory listo escuchando en el puerto %s", PUERTO_ESCUCHA);

    while(1) {
        // Se genera memoria dinamica en el socket para que 
        // No se sobreescriban entre si
        int* socket_cliente = malloc(sizeof(int));
        
        // El programa espera a que alguien se conecte
        *socket_cliente = esperar_cliente(server_fd); 

        if (*socket_cliente != -1) {
            log_info(memory_logger, "¡Se detectó una nueva conexión!");
            
            // Creamos un hilo exclusivo para el cliente
            pthread_t hilo_cliente;
            pthread_create(&hilo_cliente, NULL, atender_cliente_memoria, socket_cliente);
            
            // Para que el hilo se limpie solo cuando termine
            pthread_detach(hilo_cliente); 
        } else {
            // Si hubo un error en accept(), liberamos la memoria 
            free(socket_cliente);
            log_error(memory_logger, "Error al aceptar una nueva conexión");
        }
    }
}