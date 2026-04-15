#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "memorystick_gestor.h"
#include "conexiones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log* logger;
t_config* config;
char* puerto_escucha;
char* ip_memoria;     
char* puerto_memoria;

// INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger = log_create("memory_stick.log", "MEMORY_STICK", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando Memory Stick...");

    config = config_create("memory_stick.config");
    if (config == NULL) {
        log_error(logger, "No se encontró el archivo memory_stick.config");
        exit(EXIT_FAILURE); 
    }

    puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    ip_memoria     = config_get_string_value(config, "IP_MEMORIA");     
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA"); 

    log_info(logger, "Configuración cargada correctamente.");
}

// RUTINA DE ATENCIÓN DE CLIENTES 
void* manejar_cliente(void* void_socket) {
    int socket_cliente = *(int*)void_socket;
    free(void_socket); 

    log_info(logger, "Atendiendo nuevo cliente (ej: CPU) en el socket: %d", socket_cliente);

    while(1) {
        // Acá el Memory Stick va a recibir peticiones de la CPU
        break; 
    }

    log_info(logger, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}


int main(int argc, char* argv[]) {

    inicializar_gestor();
    
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger, "Kernel Memory");
    
    if (socket_memoria == -1) {
        log_error(logger, "No se pudo conectar a Kernel Memory. Cerrando Memory Stick...");
        exit(EXIT_FAILURE);
    }
    
    log_info(logger, "## Conectado a Kernel Memory"); 

    iniciar_servidor_modulo(puerto_escucha, logger, "Memory Stick", atender_cliente_memory_stick);

    return 0;
}