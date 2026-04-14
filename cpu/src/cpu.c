#include <stdlib.h>
#include <stdio.h>

#include "cpu_gestor.h"
#include "conexiones.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger_cpu;
t_config* config_cpu;

char* ip_memoria;
char* puerto_memoria;
char* ip_scheduler;
char* puerto_scheduler;
char* ip_memory_stick;     // 👇
char* puerto_memory_stick; // 👇

// 2. INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger_cpu = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    log_info(logger_cpu, "Iniciando CPU...");

    config_cpu = config_create("cpu.config");
    if (config_cpu == NULL) {
        log_error(logger_cpu, "No se encontró el archivo cpu.config");
        exit(EXIT_FAILURE); 
    }

    ip_memoria          = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria      = config_get_string_value(config_cpu, "PUERTO_MEMORIA");
    ip_scheduler        = config_get_string_value(config_cpu, "IP_SCHEDULER");
    puerto_scheduler    = config_get_string_value(config_cpu, "PUERTO_SCHEDULER");
    
    //Leemos las nuevas claves del archivo (Asegurate de que estén en tu cpu.config)
    ip_memory_stick     = config_get_string_value(config_cpu, "IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config_cpu, "PUERTO_MEMORY_STICK");

    log_info(logger_cpu, "Configuración cargada correctamente.");
}

// 3. MAIN
int main(int argc, char* argv[]) {
    inicializar_gestor(); 
    
    // Nos conectamos a todos los módulos necesarios
    // int socket_memoria      = conectar_a_memoria();
    // int socket_kernel       = conectar_a_kernel();
    // int socket_memory_stick = conectar_a_memory_stick(); // Conexión lista

    int socket_memoria      = conectar_a_modulo(ip_memoria, puerto_memoria, logger_cpu, "Kernel Memory");
    int socket_kernel       = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_cpu, "Kernel Scheduler");
    int socket_memory_stick = conectar_a_modulo(ip_memory_stick, puerto_memory_stick, logger_cpu, "Memory Stick");

    log_info(logger_cpu, "CPU iniciada y conectada a todos los módulos. Esperando órdenes...");

    // Ciclo de instrucción
    while (1) {
        break; 
    }

    // log_destroy(logger_cpu);
    // config_destroy(config_cpu);

    return 0;
}