#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "memorystick_gestor.h"
#include "conexiones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log* logger_stick;
t_config* config_stick;
char* puerto_escucha;
char* ip_memoria;     
char* puerto_memoria;

// INICIALIZAMOS EL GESTOR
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


int main(int argc, char* argv[]) {

    logger_stick = log_create("memory_stick.log", "MEMORY_STICK", 1, LOG_LEVEL_INFO);
    log_info(logger_stick, "Iniciando Memory Stick...");

    if (argc<2){
        log_error(logger_stick, "Faltan parámetros. Uso: %s [Archivo Config]", argv[0]);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    inicializar_gestor(path_config);
    
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_stick, "Kernel Memory");
    
    if (socket_memoria == -1) {
        log_error(logger_stick, "No se pudo conectar a Kernel Memory. Cerrando Memory Stick...");
        exit(EXIT_FAILURE);
    }
    
    log_info(logger_stick, "## Conectado a Kernel Memory"); 

    iniciar_servidor_modulo(puerto_escucha, logger_stick, "Memory Stick", atender_cliente_memory_stick);

    return 0;
}