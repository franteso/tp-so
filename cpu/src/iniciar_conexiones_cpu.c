#include "iniciar_conexiones_cpu.h"
#include "cpu_gestor.h"
#include "utils.h"

void inicializar_gestor(char* path_config) {
    config_cpu = config_create(path_config);
    if (config_cpu == NULL) {
        log_error(logger_cpu, "No se encontró el archivo de configuración.");
        exit(EXIT_FAILURE); 
    }

    ip_memoria          = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria      = config_get_string_value(config_cpu, "PUERTO_MEMORIA");
    ip_scheduler        = config_get_string_value(config_cpu, "IP_SCHEDULER");
    puerto_scheduler    = config_get_string_value(config_cpu, "PUERTO_SCHEDULER");
    ip_memory_stick     = config_get_string_value(config_cpu, "IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config_cpu, "PUERTO_MEMORY_STICK");

    log_info(logger_cpu, "Configuración cargada correctamente.");
}

