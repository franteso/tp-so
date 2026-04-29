#include "iniciar_conexiones_memory_stick.h"
#include "memorystick_gestor.h"
#include "utils.h" 


void inicializar_gestor(char* path_config) {

    config_stick = config_create(path_config);
    if (config_stick == NULL) {
        log_error(logger_stick, "No se encontró el archivo memory_stick.config");
        exit(EXIT_FAILURE); 
    }

    puerto_escucha = config_get_string_value(config_stick, "PUERTO_ESCUCHA");
    ip_memoria     = config_get_string_value(config_stick, "IP_MEMORIA");     
    puerto_memoria = config_get_string_value(config_stick, "PUERTO_MEMORIA"); 

    log_info(logger_stick, "Configuración cargada correctamente.");
}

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