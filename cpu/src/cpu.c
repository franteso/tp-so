#include <stdlib.h>
#include <stdio.h>

#include "cpu_gestor.h"
#include "conexiones.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger;
t_config* config;

char* ip_memoria;
char* puerto_memoria;
char* ip_kernel;
char* puerto_kernel;
char* ip_memory_stick;     // 👇
char* puerto_memory_stick; // 👇

// 2. INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando CPU...");

    config = config_create("cpu.config");
    if (config == NULL) {
        log_error(logger, "❌ No se encontró el archivo cpu.config");
        exit(EXIT_FAILURE); 
    }

    ip_memoria          = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria      = config_get_string_value(config, "PUERTO_MEMORIA");
    ip_kernel           = config_get_string_value(config, "IP_KERNEL");
    puerto_kernel       = config_get_string_value(config, "PUERTO_KERNEL");
    
    // 👇 Leemos las nuevas claves del archivo (Asegurate de que estén en tu cpu.config)
    ip_memory_stick     = config_get_string_value(config, "IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config, "PUERTO_MEMORY_STICK");

    log_info(logger, "Configuración cargada correctamente.");
}

// 3. MAIN
int main(int argc, char* argv[]) {
    inicializar_gestor();
    
    // Nos conectamos a todos los módulos necesarios
    int socket_memoria      = conectar_a_memoria();
    int socket_kernel       = conectar_a_kernel();
    int socket_memory_stick = conectar_a_memory_stick(); // 👇 Conexión lista

    log_info(logger, "🚀 CPU iniciada y conectada a todos los módulos. Esperando órdenes...");

    // Ciclo de instrucción
    while (1) {
        break; 
    }

    return 0;
}