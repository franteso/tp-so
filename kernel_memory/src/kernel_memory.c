#include "utils.h"
#include "iniciar_conexiones_kernel_memory.h"
#include "memory_gestor.h"

t_log *logger_memory;
t_config *memory_config;

char *puerto_escucha;
char *log_level;
int segment_max_size;
char *allocation_strategy;
int instruction_delay;
int compaction_delay;
char *scripts_basepath;

t_dictionary *procesos_activos;
pthread_mutex_t mutex_procesos;

t_list *sticks_conectados;
pthread_mutex_t mutex_sticks;

t_list *sockets_cpus;
pthread_mutex_t mutex_cpus;

t_list *huecos_libres;
pthread_mutex_t mutex_segment;

int total_mem_size=0;

int socket_scheduler;
pthread_mutex_t mutex_socket_scheduler;
int socket_scheduler_notificaciones = -1;
pthread_mutex_t mutex_socket_notificaciones;
int socket_swap;

int file_size;
int block_size;

bool *swap_bloques_libres;
int total_bloques_swap;
pthread_mutex_t mutex_swap;

int main(int argc, char *argv[])
{
    logger_memory = log_create("memory.log", "MEMORY", 1, LOG_LEVEL_INFO);
    log_info(logger_memory, "Iniciando módulo Kernel Memory...");

    procesos_activos = dictionary_create();
    pthread_mutex_init(&mutex_procesos, NULL);

    sticks_conectados = list_create();
    pthread_mutex_init(&mutex_sticks, NULL);

    sockets_cpus = list_create();
    pthread_mutex_init(&mutex_cpus, NULL);

    huecos_libres = list_create();
    pthread_mutex_init(&mutex_segment, NULL);

    pthread_mutex_init(&mutex_swap, NULL);

    pthread_mutex_init(&mutex_socket_scheduler, NULL);
    pthread_mutex_init(&mutex_socket_notificaciones, NULL);

    total_mem_size = 0;

    if (argc < 2)
    {
        log_error(logger_memory, "Error: Falta indicar el path del archivo de configuracion.\n");
        log_info(logger_memory, "Uso: %s [Archivo Config]\n", argv[0]);
        return EXIT_FAILURE;
    }
    char *path_config = argv[1];
    inicializar_gestor(path_config);
    iniciar_servidor_modulo(puerto_escucha, logger_memory, "Kernel Memory", atender_cliente_memoria);

    return 0;
}
