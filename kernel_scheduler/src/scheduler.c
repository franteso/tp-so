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
t_log* logger;
t_config* config;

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
    logger = log_create("scheduler.log", "SCHEDULER", 1, LOG_LEVEL_INFO);
    log_info(logger, "Iniciando Kernel Scheduler...");

    // B. Leemos el archivo de configuración
    config = config_create("scheduler.config");
    if (config == NULL) {
        log_error(logger, "❌ Error Fatal: No se encontró el archivo scheduler.config");
        exit(EXIT_FAILURE); 
    }

    // C. Cargamos las variables globales
    puerto_escucha          = config_get_string_value(config, "PUERTO_ESCUCHA");
    ip_memoria              = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria          = config_get_string_value(config, "PUERTO_MEMORIA");
    algoritmo_planificacion = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    quantum                 = config_get_int_value(config, "QUANTUM");

    log_info(logger, "Configuración cargada correctamente.");
    log_info(logger, "Algoritmo: %s | Quantum: %d", algoritmo_planificacion, quantum);
}

// ==============================================================================
// 3. RUTINA DE ATENCIÓN DE CLIENTES (Lo que ejecuta cada Hilo)
// ==============================================================================
void* manejar_cliente(void* void_socket) {
    // Recuperamos el número de socket y liberamos la memoria dinámica
    int socket_cliente = *(int*)void_socket;
    free(void_socket); 

    log_info(logger, "Atendiendo nuevo cliente en el socket: %d", socket_cliente);

    // Acá adentro va a ir tu lógica de recibir paquetes. 
    // Por ahora lo dejamos en un bucle infinito de prueba simulando la conexión viva.
    while(1) {
        // Ejemplo de lo que vendrá después:
        // int cod_op = recibir_operacion(socket_cliente); 
        // if (cod_op == -1) break; // Si se desconecta, salimos del while
        
        break; // BORRAR ESTE BREAK cuando implementes la recepción de mensajes reales
    }

    log_info(logger, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}

// ==============================================================================
// 4. MAIN - PUNTO DE ENTRADA
// ==============================================================================
int main(int argc, char* argv[]) {
    // 1. Cargamos las variables del .config
    inicializar_gestor();
    
    // 2. Actuamos como CLIENTE conectándonos a la Memoria
    int socket_memoria = conectar_a_memoria();

    // 3. Actuamos como SERVIDOR prendiendo el nuestro
    int socket_servidor = arrancar_servidor_scheduler();

    log_info(logger, "🚀 Scheduler listo y esperando conexiones (Modo Multihilo)...");

    // 4. BUCLE INFINITO DE ACEPTACIÓN DE CLIENTES
    while (1) {
        // Nos quedamos bloqueados acá hasta que la CPU o el I/O toquen la puerta
        int socket_cliente = esperar_cliente(socket_servidor);
        
        if (socket_cliente != -1) {
            log_info(logger, "🤝 ¡Nueva conexión recibida! Creando hilo de atención...");

            // Reservamos memoria para pasarle el socket al hilo sin que se pise con el siguiente
            int* socket_para_hilo = malloc(sizeof(int));
            if (socket_para_hilo == NULL) {
                log_error(logger, "Error al reservar memoria para el socket del hilo");
                continue;
            }
            *socket_para_hilo = socket_cliente;

            // Creamos el hilo
            pthread_t hilo_cliente;
            if (pthread_create(&hilo_cliente, NULL, manejar_cliente, (void*)socket_para_hilo) != 0) {
                log_error(logger, "❌ No se pudo crear el hilo para el cliente");
                free(socket_para_hilo);
            } else {
                // Hacemos detach para que el sistema libere los recursos del hilo cuando termine
                pthread_detach(hilo_cliente);
            }
        }
    }

    // A fines prácticos el programa nunca llega acá por el while(1), 
    // pero es buena práctica ponerlo.
    return 0;
}