#include "iniciar_conexiones_cpu.h"
#include "cpu_gestor.h"
#include "utils.h"

void inicializar_gestor(char* path_config) {
    config_cpu = config_create(path_config);
    if (config_cpu == NULL) {
        log_error(logger_cpu, "No se encontró el archivo de configuración.");
        exit(EXIT_FAILURE); 
    }

    ip_memoria          = config_get_string_value(config_cpu, "IP_MEMORIA");
    puerto_memoria      = config_get_string_value(config_cpu, "PUERTO_MEMORIA");
    ip_scheduler        = config_get_string_value(config_cpu, "IP_SCHEDULER");
    puerto_scheduler    = config_get_string_value(config_cpu, "PUERTO_SCHEDULER");
    ip_memory_stick     = config_get_string_value(config_cpu, "IP_MEMORY_STICK");
    puerto_memory_stick = config_get_string_value(config_cpu, "PUERTO_MEMORY_STICK");

    log_info(logger_cpu, "Configuración cargada correctamente.");
}

// int conectar_a_memoria(void) {
//     log_info(logger, "Intentando conectar a Kernel Memory en %s:%s...", ip_memoria, puerto_memoria);
//     int socket_memoria = crear_conexion(ip_memoria, puerto_memoria);
//     if (socket_memoria == -1) log_error(logger, "❌ Falló la conexión con Kernel Memory.");
//     else log_info(logger, "✅ Conectado a Kernel Memory (Socket: %d)", socket_memoria);
//     return socket_memoria;
// }

// int conectar_a_kernel(void) {
//     log_info(logger, "Intentando conectar al Kernel en %s:%s...", ip_kernel, puerto_kernel);
//     int socket_kernel = crear_conexion(ip_kernel, puerto_kernel);
//     if (socket_kernel == -1) log_error(logger, "❌ Falló la conexión con el Kernel.");
//     else log_info(logger, "✅ Conectado al Kernel (Socket: %d)", socket_kernel);
//     return socket_kernel;
// }

// // 👇 La nueva conexión al Memory Stick
// int conectar_a_memory_stick(void) {
//     log_info(logger, "Intentando conectar al Memory Stick en %s:%s...", ip_memory_stick, puerto_memory_stick);
//     int socket_ms = crear_conexion(ip_memory_stick, puerto_memory_stick);
//     if (socket_ms == -1) log_error(logger, "❌ Falló la conexión con el Memory Stick.");
//     else log_info(logger, "✅ Conectado al Memory Stick (Socket: %d)", socket_ms);
//     return socket_ms;
// }

// funcion para evitar duplicación de código
