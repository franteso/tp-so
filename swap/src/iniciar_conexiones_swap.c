#include "iniciar_conexiones_swap.h"
#include "swap_gestor.h"
#include "utils.h"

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
