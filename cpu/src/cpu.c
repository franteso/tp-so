#include <stdlib.h>
#include <stdio.h>

#include "cpu_gestor.h"
#include "iniciar_conexiones_cpu.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger_cpu;
t_config* config_cpu;

char* ip_memoria;
char* puerto_memoria;
char* ip_scheduler;
char* puerto_scheduler;
char* ip_memory_stick;     
char* puerto_memory_stick;


// 3. MAIN
int main(int argc, char* argv[]) {

    logger_cpu = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    log_info(logger_cpu, "Iniciando módulo CPU...");

    if (argc < 3) {
        log_error(logger_cpu, "Error: faltan argumentos. Uso: ./bin/cpu [Archivo Config] [Identificador]");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];
    char* id_cpu = argv[2];

    log_info(logger_cpu, "Identificador recibido: %s", id_cpu);

    inicializar_gestor(path_config);

    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_cpu, "Kernel Memory");
    int socket_kernel = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_cpu, "Kernel Scheduler");
    int socket_memory_stick = conectar_a_modulo(ip_memory_stick, puerto_memory_stick, logger_cpu, "Memory Stick");

    if (socket_memoria == -1 || socket_kernel == -1 || socket_memory_stick == -1) {
        log_error(logger_cpu, "No se pudo iniciar CPU porque falló una conexión.");
        return EXIT_FAILURE;
    }

    log_info(logger_cpu, "CPU iniciada y conectada a todos los módulos.");

    while (1) {
        int operacion = recibir_operacion(socket_kernel)

        if (operacion == -1){
            log_error (logger_cpu, "El Kernel se desconectó")
            break;
        }
        switch (operacion){
            case PROCESO_A_EJECUTAR: ejecutar_proceso_en_cpu();
            break;
            default log_error(logger_cpu, "Operación desconocida")
            break;
        }
        break; // después lo van a sacar
    }

    return 0;
}