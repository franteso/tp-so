#include <stdlib.h>
#include <stdio.h>

#include "swap_gestor.h"
#include "conexiones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log* logger_swap;
t_config* config_swap;

char* ip_memoria;
char* puerto_memoria;

// INICIALIZAMOS EL GESTOR
void inicializar_gestor(char* path_config) {

    config_swap = config_create(path_config);
    if (config_swap == NULL) {
        log_error(logger_swap, "No se encontró el archivo swap.config");
        exit(EXIT_FAILURE); 
    }

    ip_memoria     = config_get_string_value(config_swap, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config_swap, "PUERTO_MEMORIA");

    log_info(logger_swap, "Configuración cargada correctamente.");
}


int main(int argc, char* argv[]) {
    logger_swap = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
    log_info(logger_swap, "Iniciando módulo SWAP...");

    if (argc < 2) {
        log_error(logger_swap, "Error: Falta indicar el path del archivo de configuracion.\n");
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    inicializar_gestor(path_config);
    
    // Actuamos como CLIENTE
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_swap, "Kernel Memory");

    if (socket_memoria != -1) {
        log_info(logger_swap, "SWAP iniciado y conectado. Esperando instrucciones de la Memoria...");
    } else {
        log_error(logger_swap, "No se puede operar sin conexión a Memoria. Abortando.");
        return EXIT_FAILURE; // Si no hay memoria, el Swap no sirve de nada, mejor apagarlo.
    }

   
    while (1) {
        // Acá se va a quedar bloqueado esperando que la Memoria le mande un paquete
        // int operacion = recibir_operacion(socket_memoria);
        
        break; // BORRAR este break cuando se implemente la recepción de mensajes
    }

    return 0;
}