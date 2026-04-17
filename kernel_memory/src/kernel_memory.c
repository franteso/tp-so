#include "./utils.h"
#include "conexion.h"
#include "memory_gestor.h"


t_log* logger_memory;
t_config* memory_config;
char* PUERTO_ESCUCHA;
int TAM_MEMORIA;
int TAM_PAGINA;
int RETARDO_RESPUESTA;

void inicializar_gestor(char* path_config) {
    memory_config = config_create(path_config);
    if (memory_config == NULL) {
        log_error(logger_memory, "Error: No se pudo leer el archivo de configuracion.\n");
        exit(EXIT_FAILURE);
    }

    PUERTO_ESCUCHA = config_get_string_value(memory_config, "PUERTO_ESCUCHA");
    TAM_MEMORIA = config_get_int_value(memory_config, "TAM_MEMORIA");
    TAM_PAGINA = config_get_int_value(memory_config, "TAM_PAGINA");
    RETARDO_RESPUESTA = config_get_int_value(memory_config, "RETARDO_RESPUESTA");

}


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

}
