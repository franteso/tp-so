#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "scheduler_gestor.h"
#include "conexiones.h"
#include "utils.h"

// ==============================================================================
// 1. DEFINICIÓN DE VARIABLES GLOBALES
// Estas son las variables reales. En scheduler_gestor.h solo dijimos que existían (extern).
// ==============================================================================
t_log* logger_scheduler;
t_config* config_scheduler;

char* puerto_escucha;
char* ip_memoria;
char* puerto_memoria;
char* algoritmo_planificacion;
int quantum;

// ==============================================================================
// 2. INICIALIZACIÓN DEL GESTOR (Logger y Configuración)
// ==============================================================================
void inicializar_gestor(void) {
    // A. Iniciamos el logger PRIMERO (Mostramos todo en consola y guardamos en archivo)
    logger_scheduler = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
    log_info(logger_scheduler, "Iniciando Kernel Scheduler...");

    // B. Leemos el archivo de configuración
    config_scheduler = config_create("scheduler.config");
    if (config_scheduler == NULL) {
        log_error(logger_scheduler, "Error Fatal: No se encontró el archivo scheduler.config");
        exit(EXIT_FAILURE); 
    }

    // C. Cargamos las variables globales
    puerto_escucha          = config_get_string_value(config_scheduler, "PUERTO_ESCUCHA");
    ip_memoria              = config_get_string_value(config_scheduler, "IP_MEMORIA");
    puerto_memoria          = config_get_string_value(config_scheduler, "PUERTO_MEMORIA");
    algoritmo_planificacion = config_get_string_value(config_scheduler, "ALGORITMO_PLANIFICACION");
    quantum                 = config_get_int_value(config_scheduler, "QUANTUM");

    log_info(logger_scheduler, "Configuración cargada correctamente.");
    log_info(logger_scheduler, "Algoritmo: %s | Quantum: %d", algoritmo_planificacion, quantum);
}

// ==============================================================================
// 3. RUTINA DE ATENCIÓN DE CLIENTES (Lo que ejecuta cada Hilo)
// ==============================================================================
void* manejar_cliente(void* void_socket) {
    // Recuperamos el número de socket y liberamos la memoria dinámica
    int socket_cliente = *(int*)void_socket;
    free(void_socket); 

    log_info(logger_scheduler, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    // Acá adentro va a ir tu lógica de recibir paquetes. 
    // Por ahora lo dejamos en un bucle infinito de prueba simulando la conexión viva.
    while(1) {
        // Ejemplo de lo que vendrá después:
        // int cod_op = recibir_operacion(socket_cliente); 
        // if (cod_op == -1) break; // Si se desconecta, salimos del while
        
        break; // Borrar break cuando se implemente la recepción de mensajes reales
    }

    log_info(logger_scheduler, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}

// ==============================================================================
// 4. MAIN - PUNTO DE ENTRADA
// ==============================================================================
int main(int argc, char* argv[]) {
    // 1. Cargamos las variables del .config
    inicializar_gestor();
    
    // 2. Actuamos como CLIENTE conectándonos a la Memoria
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_scheduler, "Kernel Memory");

    // 3. Actuamos como SERVIDOR prendiendo el nuestro
    int socket_servidor = arrancar_servidor_scheduler();

    log_info(logger_scheduler, "🚀 Scheduler listo y esperando conexiones (Modo Multihilo)...");

    // 4. BUCLE INFINITO DE ACEPTACIÓN DE CLIENTES
    while (1) {
        // Nos quedamos bloqueados acá hasta que la CPU o el I/O toquen la puerta
        int socket_cliente = esperar_cliente(socket_servidor);
        
        if (socket_cliente != -1) {
            log_info(logger_scheduler, "¡Nueva conexión recibida! Creando hilo de atención...");

            // Reservamos memoria para pasarle el socket al hilo sin que se pise con el siguiente
            int* socket_para_hilo = malloc(sizeof(int));
            if (socket_para_hilo == NULL) {
                log_error(logger_scheduler, "Error al reservar memoria para el socket del hilo");
                continue;
            }
            *socket_para_hilo = socket_cliente;

            // Creamos el hilo
            pthread_t hilo_cliente;
            if (pthread_create(&hilo_cliente, NULL, manejar_cliente, (void*)socket_para_hilo) != 0) {
                log_error(logger_scheduler, "No se pudo crear el hilo para el cliente");
                free(socket_para_hilo);
            } else {
                // detach para que el sistema libere los recursos del hilo cuando termine
                pthread_detach(hilo_cliente);
            }
        }
    }

    return 0;
}