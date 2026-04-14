#include <stdlib.h>
#include <stdio.h>

#include "io_gestor.h"
#include "conexiones.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger;
t_config* config;

char* ip_kernel;
char* puerto_kernel;

// 2. INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger = log_create("io.log", "I/O", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando módulo de I/O...");

    config = config_create("io.config");
    if (config == NULL) {
        log_error(logger, "❌ No se encontró el archivo io.config");
        exit(EXIT_FAILURE); 
    }

    ip_kernel     = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel = config_get_string_value(config, "PUERTO_KERNEL");

    log_info(logger, "Configuración cargada correctamente.");
}

// 3. MAIN
int main(int argc, char* argv[]) {
    inicializar_gestor();
    
    // Actuamos como CLIENTE del Scheduler/Kernel
    int socket_kernel = conectar_a_kernel();

    if (socket_kernel != -1) {
        log_info(logger, "🚀 Módulo I/O iniciado y conectado. Esperando peticiones del Kernel...");
    } else {
        log_error(logger, "❌ No se puede operar sin conexión al Kernel. Abortando.");
        return EXIT_FAILURE; // Si no hay Kernel, el I/O no tiene a quién responderle
    }

    // Bucle de comunicación con el Kernel
    while (1) {
        // Acá el módulo se quedará bloqueado (con un recv) esperando que el Kernel le asigne una tarea
        
        break; // BORRAR este break cuando programemos los paquetes
    }

    return 0;
}