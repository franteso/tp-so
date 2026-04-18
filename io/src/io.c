#include <stdlib.h>
#include <stdio.h>

#include "io_gestor.h"
#include "conexiones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log* logger_io;
t_config* config;

char* ip_kernel;
char* puerto_kernel;


void inicializar_gestor(char* config_path) {

    config = config_create(config_path);
    if (config == NULL) {
        log_error(logger_io, "❌ No se encontró el archivo io.config");
        exit(EXIT_FAILURE); 
    }

    ip_kernel     = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");

    log_info(logger_io, "Configuración cargada correctamente.");
}

int main(int argc, char* argv[]) {
    logger_io = log_create("io.log", "I/O", 1, LOG_LEVEL_INFO);
    log_info(logger_io, "Iniciando módulo de I/O...");

    if (argc < 3) {
    log_error(logger_io, "Faltan parámetros. Uso: %s [Archivo Config] [Tipo]", argv[0]);
       // log_destroy(logger_io);
    return EXIT_FAILURE;
                    }   
    char* path_config = argv[1];
    char* tipo_IO = argv[2];
    inicializar_gestor(path_config);
    
    // cliente del Scheduler/Kernel
    int socket_kernel = conectar_a_modulo(ip_kernel, puerto_kernel, logger_io, "Kernel Scheduler");

    if (socket_kernel != -1) {
        log_info(logger_io, "## Conectado a Kernel Scheduler");
    } else {
        log_error(logger_io, "No se puede operar sin conexión al Kernel. Abortando.");
        return EXIT_FAILURE; // Si no hay Kernel, el I/O no sabe a quién responderle
    }

    // Bucle de comunicación con el Kernel
    while (1) {
        // Acá el módulo se quedar esperando que el Kernel le asigne una tarea
        
        break; // BORRAR este break cuando programemos los paquetes
    }

    return 0;
}