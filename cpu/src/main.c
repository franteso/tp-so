#include <utils/utils.h>

int main(int argc, char* argv[]) 
{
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
