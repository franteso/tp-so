git #include <utils/utils.h>
#include "scheduler_gestor.h"
#include <commons/log.h>    // Para usar el logger
#include <commons/config.h> // Para leer el archivo .config
#include <commons/string.h> // Si vas a manipular textos


// Declaramos  variables globales 
t_log* scheduler_logger;
t_config* scheduler_config;
char* PUERTO_ESCUCHA;
char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* ALGORITMO_PLANIFICACION;
int QUANTUM;

void inicializar_gestor() {
    scheduler_config = config_create("scheduler.config");
    if (scheduler_config == NULL) {
        printf("Error: No se encontró el archivo scheduler.config\n");
        abort();
    }
    // Leemos los valores del archivo config
    PUERTO_ESCUCHA = config_get_string_value(scheduler_config, "PUERTO_ESCUCHA");
    IP_MEMORIA = config_get_string_value(scheduler_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(scheduler_config, "PUERTO_MEMORIA");
    ALGORITMO_PLANIFICACION = config_get_string_value(scheduler_config, "ALGORITMO_PLANIFICACION");
    QUANTUM = config_get_int_value(scheduler_config, "QUANTUM");

    // Creamos el logger
    scheduler_logger = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
}

int main(int argc, char* argv[]) 
{
    inicializar_gestor();
    
    t_log* logger = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
    
    // 1. PRIMERO: Actuar como CLIENTE (Conectarse a la Memory)
    // Usamos el puerto 8001 para la Memory
    int conexion_memoria = crear_conexion("127.0.0.1", "8001");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel Memory con éxito");
    }

    // 2. SEGUNDO: Actuar como SERVIDOR (Esperar a la CPU)
    // Usamos un puerto distinto para el Scheduler
    int servidor_fd = iniciar_servidor("8002");
    log_info(logger, "Kernel Scheduler escuchando en puerto 8002...");

    // Esperamos a la CPU
    int fd_cpu = esperar_cliente(servidor_fd);
    if (fd_cpu != -1) {
        log_info(logger, "¡La CPU se ha conectado!");
    }

    // 3. SEGUIR ESPERANDO (módulo de I/O)
    log_info(logger, "Esperando conexión de módulo I/O...");
    int fd_io = esperar_cliente(servidor_fd);
    if (fd_io != -1) {
        log_info(logger, "¡Un módulo de I/O se ha conectado!");
    }

}


