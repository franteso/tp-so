#include <stdlib.h>
#include <stdio.h>

#include "io_gestor.h"
#include "conexiones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log* logger_io;
t_config* config_io;

char* ip_kernel;
char* puerto_kernel;


void inicializar_gestor(void) {
    logger_io = log_create("io.log", "I/O", 1, LOG_LEVEL_INFO);
    log_info(logger_io, "Iniciando módulo de I/O...");

    config_io = config_create("io.config");
    if (config_io == NULL) {
        log_error(logger_io, "No se encontró el archivo io.config");
        exit(EXIT_FAILURE); 
    }

    ip_kernel     = config_get_string_value(config_io, "IP_SCHEDULER");
    puerto_kernel = config_get_string_value(config_io, "PUERTO_SCHEDULER");

    log_info(logger_io, "Configuración cargada correctamente.");
}

int main(int argc, char* argv[]) {
    inicializar_gestor();
    
    // cliente del Scheduler/Kernel
    int socket_kernel = conectar_a_modulo(ip_kernel, puerto_kernel, logger_io, "Kernel Scheduler");

    if (socket_kernel != -1) {
        log_info(logger_io, "Módulo I/O iniciado y conectado. Esperando peticiones del Kernel...");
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