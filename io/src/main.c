#include <utils/utils.h>
#include "io_gestor.h"

// 1. Declaramos las variables reales
t_log* io_logger;
t_config* io_config;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_SCHEDULER;
char* PUERTO_SCHEDULER;
char* TIPO_INTERFAZ;
int TIEMPO_UNIDAD_TRABAJO;

void inicializar_gestor(char* path_config) {
    io_config = config_create(path_config);
    if (io_config == NULL) {
        printf("Error: No se encontró %s\n", path_config);
        abort();
    }

    // 2. Cargamos los valores
    IP_MEMORIA = config_get_string_value(io_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(io_config, "PUERTO_MEMORIA");
    IP_SCHEDULER = config_get_string_value(io_config, "IP_SCHEDULER");
    PUERTO_SCHEDULER = config_get_string_value(io_config, "PUERTO_SCHEDULER");
    
    TIPO_INTERFAZ = config_get_string_value(io_config, "TIPO_INTERFAZ");
    TIEMPO_UNIDAD_TRABAJO = config_get_int_value(io_config, "TIEMPO_UNIDAD_TRABAJO");

    io_logger = log_create("io.log", "IO", 1, LOG_LEVEL_INFO);
}

int main(int argc, char* argv[]) 
{
t_log* logger = log_create("io.log", "IO", 1, LOG_LEVEL_INFO);
    
    // 1. PRIMERO: Actuar como CLIENTE (Conectarse al scheduler)
    // Usamos el puerto 8002  para la Memory
    int conexion_memoria = crear_conexion("127.0.0.1", "8002");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel scheduler con éxito");
    }



}
