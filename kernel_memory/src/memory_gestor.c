#include "memory_gestor.h"

char* PUERTO_ESCUCHA;
char* LOG_LEVEL;
int SEGMENT_MAX_SIZE;
char* ALLOCATION_STRATEGY;
int INSTRUCTION_DELAY;
int COMPACTION_DELAY;
char* SCRIPTS_BASEPATH;

// --- LISTA GLOBAL DE PROCESOS EN MEMORIA ---
t_list* procesos_memoria;

// --- LIBRERÍAS PARA MANEJO DE STRINGS ---
#include <commons/string.h>
#include <string.h>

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

    // Inicializamos la lista donde se van a guardar los procesos cargados en memoria
    procesos_memoria = list_create();

    log_info(logger_memory, "Configuración del Kernel Memory cargada correctamente.");
}

void* atender_cliente_memoria(void* arg) {
    // Extraemos el socket y liberamos la memoria que pedimos en el while
    int socket_cliente = *(int*)arg;
    free(arg);

    log_info(logger_memory, "Atendiendo a un nuevo cliente en el socket %d", socket_cliente);


    return NULL;
}

// --- CREAR PROCESO EN MEMORIA ---
// Crea un proceso y carga sus instrucciones desde archivo
void crear_proceso_memoria(uint32_t pid, char* path_relativo) {

    // 1. Crear estructura del proceso
    t_proceso_memoria* proceso = malloc(sizeof(t_proceso_memoria));

    proceso->pid = pid;

    // 2. Armar path completo (BASEPATH + archivo)
    char* path_completo = string_new();
    string_append(&path_completo, SCRIPTS_BASEPATH);
    string_append(&path_completo, path_relativo);

    proceso->path_instrucciones = path_completo;

    // 3. Crear lista de instrucciones
    proceso->instrucciones = list_create();

    // 4. Abrir archivo
    FILE* archivo = fopen(path_completo, "r");

    if (archivo == NULL) {
        log_error(logger_memory, "No se pudo abrir el archivo de instrucciones");
        return;
    }

    // 5. Leer línea por línea
    char* linea = NULL;
    size_t len = 0;

    while (getline(&linea, &len, archivo) != -1) {

        // Sacar el '\n'
        linea[strcspn(linea, "\n")] = '\0';

        // Guardar copia en la lista
        char* instruccion = strdup(linea);
        list_add(proceso->instrucciones, instruccion);
    }

    free(linea);
    fclose(archivo);

    // 6. Agregar proceso a la lista global
    list_add(procesos_memoria, proceso);

    log_info(logger_memory, "Proceso %d cargado en memoria", pid);
}

// --- OBTENER INSTRUCCIÓN DE UN PROCESO ---
// Busca un proceso por PID y devuelve la instrucción correspondiente al Program Counter (PC).
char* obtener_instruccion(uint32_t pid, uint32_t pc) {

    for (int i = 0; i < list_size(procesos_memoria); i++) {

        t_proceso_memoria* proceso = list_get(procesos_memoria, i);

        if (proceso->pid == pid) {

            if (pc >= list_size(proceso->instrucciones)) {
                log_error(logger_memory, "PID: %d - PC fuera de rango: %d", pid, pc);
                return NULL;
            }

            char* instruccion = list_get(proceso->instrucciones, pc);

            log_info(
                logger_memory,
                "## PID: %d - Obtener instrucción: %d - Instrucción: %s",
                pid,
                pc,
                instruccion
            );

            return instruccion;
        }
    }

    log_error(logger_memory, "PID: %d - No existe el proceso en memoria.", pid);
    return NULL;
}