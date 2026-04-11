#include <utils/utils.h>

int main(int argc, char* argv[]) 
{
    t_log* logger = log_create("memorystick.log", "MEMORYSTICK", 1, LOG_LEVEL_INFO);
    
    // 1. PRIMERO: Actuar como CLIENTE (Conectarse a la Memory)
    // Usamos el puerto 8001 que definiste para la Memory
    int conexion_memoria = crear_conexion("127.0.0.1", "8001");
    if (conexion_memoria != -1) {
        log_info(logger, "Conectado a Kernel Memory con éxito");
    }
// 2. SEGUNDO: Actuar como SERVIDOR (Esperar a la CPU)
    // Usamos un puerto distinto para el Scheduler, por ejemplo 8004
    int servidor_fd = iniciar_servidor("8004");
    log_info(logger, "memory stick escuchando en puerto 8004...");

    // Esperamos a la CPU
    int fd_cpu = esperar_cliente(servidor_fd);
    if (fd_cpu != -1) {
        log_info(logger, "¡La CPU se ha conectado!");
    }
}
