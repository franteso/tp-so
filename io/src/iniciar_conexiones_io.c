#include "iniciar_conexiones_io.h"
#include "io_gestor.h"
#include "utils.h"

void inicializar_gestor(char* config_path) {
    config = config_create(config_path);
    if (config == NULL) {
        log_error(logger_io, "No se encontró el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    ip_scheduler     = config_get_string_value(config, "IP_SCHEDULER");
    puerto_scheduler = config_get_string_value(config, "PUERTO_SCHEDULER");
    log_level        = config_get_string_value(config, "LOG_LEVEL");

    log_info(logger_io, "Configuración cargada correctamente.");
}

