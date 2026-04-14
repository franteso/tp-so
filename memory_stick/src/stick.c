#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "memorystick_gestor.h"
#include "conexiones.h"
#include "utils.h"

// 1. VARIABLES GLOBALES
t_log* logger;
t_config* config;
char* puerto_escucha;
char* ip_memoria;     // 👇
char* puerto_memoria; // 👇

// 2. INICIALIZAMOS EL GESTOR
void inicializar_gestor(void) {
    logger = log_create("memory_stick.log", "MEMORY_STICK", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando Memory Stick...");

    config = config_create("memory_stick.config");
    if (config == NULL) {
        log_error(logger, "❌ No se encontró el archivo memory_stick.config");
        exit(EXIT_FAILURE); 
    }

    puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    ip_memoria     = config_get_string_value(config, "IP_MEMORIA");     // 👇
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA"); // 👇

    log_info(logger, "Configuración cargada correctamente.");
}

// 3. RUTINA DE ATENCIÓN DE CLIENTES (Para los Hilos)
void* manejar_cliente(void* void_socket) {
    int socket_cliente = *(int*)void_socket;
    free(void_socket); 

    log_info(logger, "Atendiendo nuevo cliente (ej: CPU) en el socket: %d", socket_cliente);

    while(1) {
        // Acá el Memory Stick recibirá peticiones de la CPU
        break; 
    }

    log_info(logger, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}

// 4. MAIN
int main(int argc, char* argv[]) {
    inicializar_gestor();
    
    // 👇 PASO 1: Actuar como CLIENTE (Conectarse a Memoria)
    int socket_memoria = conectar_a_memoria();

    // 👇 PASO 2: Actuar como SERVIDOR (Escuchar a la CPU)
    int socket_servidor = arrancar_servidor_memory_stick();

    log_info(logger, "🚀 Memory Stick listo y esperando conexiones...");

    // Bucle infinito para aceptar clientes
    while (1) {
        int socket_cliente = esperar_cliente(socket_servidor);
        
        if (socket_cliente != -1) {
            log_info(logger, "🤝 ¡Nueva conexión recibida! Creando hilo de atención...");

            int* socket_para_hilo = malloc(sizeof(int));
            if (socket_para_hilo == NULL) continue;
            
            *socket_para_hilo = socket_cliente;

            pthread_t hilo_cliente;
            if (pthread_create(&hilo_cliente, NULL, manejar_cliente, (void*)socket_para_hilo) != 0) {
                log_error(logger, "❌ No se pudo crear el hilo para el cliente");
                free(socket_para_hilo);
            } else {
                pthread_detach(hilo_cliente);
            }
        }
    }

    return 0;
}