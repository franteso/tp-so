#include "memory_gestor.h"

char* PUERTO_ESCUCHA;
char* LOG_LEVEL;
int SEGMENT_MAX_SIZE;
char* ALLOCATION_STRATEGY;
int INSTRUCTION_DELAY;
int COMPACTION_DELAY;
char* SCRIPTS_BASEPATH;


void inicializar_gestor(char* path_config) {
    memory_config = config_create(path_config);
    if (memory_config == NULL) {
        log_error(logger_memory, "Error: No se pudo leer el archivo de configuracion.\n");
        exit(EXIT_FAILURE);
    }

    PUERTO_ESCUCHA = config_get_string_value(memory_config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value(memory_config, "LOG_LEVEL");
    SEGMENT_MAX_SIZE = config_get_int_value(memory_config, "SEGMENT_MAX_SIZE");
    ALLOCATION_STRATEGY = config_get_string_value(memory_config, "ALLOCATION_STRATEGY");
    INSTRUCTION_DELAY = config_get_int_value(memory_config, "INSTRUCTION_DELAY");
    COMPACTION_DELAY = config_get_int_value(memory_config, "COMPACTION_DELAY");
    SCRIPTS_BASEPATH = config_get_string_value(memory_config, "SCRIPTS_BASEPATH");

    log_info(logger_memory, "Configuración del Kernel Memory cargada correctamente.");
}

void* atender_cliente_memoria(void* arg) {
    // Extraemos el socket y liberamos la memoria que pedimos en el while
    int socket_cliente = *(int*)arg;
    free(arg);

    log_info(logger_memory, "Atendiendo a un nuevo cliente en el socket %d", socket_cliente);


    return NULL;
}