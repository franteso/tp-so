#include "cpu_gestor.h"
#include <utils/utils.h>

t_log* cpu_logger;
t_config* cpu_config;

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_SCHEDULER;
char* PUERTO_SCHEDULER;
int RETARDO_INSTRUCCION;

void inicializar_gestor() {
    cpu_config = config_create("cpu.config");
    if (cpu_config == NULL) {
        printf("Error: No se encontró cpu.config\n");
        abort();
    }

    // Cargamos los valores
    IP_MEMORIA = config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_SCHEDULER = config_get_string_value(cpu_config, "IP_SCHEDULER");
    PUERTO_SCHEDULER = config_get_string_value(cpu_config, "PUERTO_SCHEDULER");
    RETARDO_INSTRUCCION = config_get_int_value(cpu_config, "RETARDO_INSTRUCCION");

    // Inicializamos el logger
    cpu_logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
}

int main(int argc, char* argv[]) 
{
    inicializar_gestor();
  t_log* logger = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    
    // 1. PRIMERO: Actuar como CLIENTE (Conectarse a la Memory)
    // Usamos el puerto 8001 que definiste para la kernell Memory
    int conexion_memoria = crear_conexion("127.0.0.1", "8001");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel Memory con éxito");
    }
    // Usamos el puerto 8004 que definiste para la Memory stick
     conexion_memoria = crear_conexion("127.0.0.1", "8004");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Memory stick con éxito");
    }
    // Usamos el puerto 8001 que definiste para la kernell scheduler
     conexion_memoria = crear_conexion("127.0.0.1", "8002");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel scheduler con éxito");
    }

}
