#include "./utils.h"
#include "conexion.h"
#include "memory_gestor.h"


t_log* logger_memory;
t_config* memory_config;


int main(int argc, char* argv[]) 
{
    logger_memory = log_create("memory.log", "MEMORY", 1, LOG_LEVEL_INFO);
    log_info(logger_memory, "Iniciando módulo Kernel Memory...");

    if (argc < 2) {
        log_error(logger_memory, "Error: Falta indicar el path del archivo de configuracion.\n");
        printf("Uso: %s [Archivo Config]\n", argv[0]); //log
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    inicializar_gestor(path_config);

    iniciar_servidor_modulo(PUERTO_ESCUCHA, logger_memory, "Kernel Memory", atender_cliente_memoria);
    
    return 0;
}
