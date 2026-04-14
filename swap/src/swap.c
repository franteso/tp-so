#include <stdlib.h>
#include <stdio.h>

#include "swap_gestor.h"
#include "conexiones.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger;
t_config* config;

char* ip_memoria;
char* puerto_memoria;

// 2. INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando módulo SWAP...");

    config = config_create("swap.config");
    if (config == NULL) {
        log_error(logger, "❌ No se encontró el archivo swap.config");
        exit(EXIT_FAILURE); 
    }

    ip_memoria     = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");

    log_info(logger, "Configuración cargada correctamente.");
}

// 3. MAIN
int main(int argc, char* argv[]) {
    inicializar_gestor();
    
    // Actuamos como CLIENTE
    int socket_memoria = conectar_a_memoria();

    if (socket_memoria != -1) {
        log_info(logger, "🚀 SWAP iniciado y conectado. Esperando instrucciones de la Memoria...");
    } else {
        log_error(logger, "❌ No se puede operar sin conexión a Memoria. Abortando.");
        return EXIT_FAILURE; // Si no hay memoria, el Swap no sirve de nada, mejor apagarlo.
    }

    // Bucle de comunicación con la Memoria
    while (1) {
        // Acá se va a quedar bloqueado esperando que la Memoria le mande un paquete
        // int operacion = recibir_operacion(socket_memoria);
        
        break; // BORRAR este break cuando se implemente la recepción de mensajes
    }

    return 0;
}