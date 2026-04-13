#include "swap_gestor.h"
#include <utils/utils.h>

t_log* swap_logger;
t_config* swap_config;

char* PUERTO_ESCUCHA;
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
int RETARDO_SWAP;
int TAM_PAGINA;

void inicializar_gestor(char* path_config) {
    swap_config = config_create(path_config);
    if (swap_config == NULL) {
        printf("Error: No se encontró %s\n", path_config);
        abort();
    }

    PUERTO_ESCUCHA = config_get_string_value(swap_config, "PUERTO_ESCUCHA");
    IP_MEMORIA = config_get_string_value(swap_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(swap_config, "PUERTO_MEMORIA");
    RETARDO_SWAP = config_get_int_value(swap_config, "RETARDO_SWAP");
    TAM_PAGINA = config_get_int_value(swap_config, "TAM_PAGINA");

    swap_logger = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
}

int main(int argc, char* argv[]) 
{
    t_log* logger = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
    
    // 1. PRIMERO: Actuar como CLIENTE (Conectarse a la Memory)
    // Usamos el puerto 8001 que definiste para la Memory
    int conexion_memoria = crear_conexion("127.0.0.1", "8001");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel Memory con éxito");
    }

}
