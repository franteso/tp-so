#include "memorystick_gestor.h"
#include <utils/utils.h>

t_log* memorystick_logger;
t_config* memorystick_config;

char* PUERTO_ESCUCHA;
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
int RETARDO_ACCESO;
int BLOCK_SIZE;

void inicializar_gestor() {
    memorystick_config = config_create("memorystick.config");
    if (memorystick_config == NULL) {
        printf("Error: No se encontró memorystick.config\n");
        abort();
    }

    PUERTO_ESCUCHA = config_get_string_value(memorystick_config, "PUERTO_ESCUCHA");
    IP_MEMORIA = config_get_string_value(memorystick_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(memorystick_config, "PUERTO_MEMORIA");
    RETARDO_ACCESO = config_get_int_value(memorystick_config, "RETARDO_ACCESO");
    BLOCK_SIZE = config_get_int_value(memorystick_config, "BLOCK_SIZE");

    memorystick_logger = log_create("memorystick.log", "MEMORY_STICK", 1, LOG_LEVEL_INFO);
}

int main(int argc, char* argv[]) 
{
    t_log* logger = log_create("memorystick.log", "MEMORYSTICK", 1, LOG_LEVEL_INFO);
    inicializar_gestor();

    // 1. PRIMERO: Actuar como CLIENTE (Conectarse a la Memory)
    // Usamos el puerto 8001 que definiste para la Memory
    int conexion_memoria = crear_conexion(IP_MEMORIA, PUERTO_MEMORIA);
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel Memory con éxito");
    }
// 2. SEGUNDO: Actuar como SERVIDOR (Esperar a la CPU)
    // Usamos un puerto distinto para el Scheduler, por ejemplo 8004
    int servidor_fd = iniciar_servidor(PUERTO_ESCUCHA);
    log_info(logger, "memory stick escuchando en puerto 8004...");

    // Esperamos a la CPU
    int fd_cpu = esperar_cliente(servidor_fd);
    if (fd_cpu != -1) {
        log_info(logger, "¡La CPU se ha conectado!");
    }
}
