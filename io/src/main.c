#include <utils/utils.h>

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
