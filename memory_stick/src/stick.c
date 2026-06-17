#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include "memorystick_gestor.h"
#include "iniciar_conexiones_memory_stick.h"
#include "utils.h"


t_log* logger_stick;
t_config* config_stick;
char* puerto_escucha;
char* ip_memoria;     
char* puerto_memoria;
void* memoria_datos_stick;
int tamanio_stick;
char* ip_escucha;
int memory_delay;


int main(int argc, char* argv[]) {

    logger_stick = log_create("memory_stick.log", "MEMORY_STICK", 1, LOG_LEVEL_INFO);
    log_info(logger_stick, "Iniciando Memory Stick...");

    if (argc<3){
        log_error(logger_stick, "Faltan parámetros. Uso: %s [Archivo Config][Tamaño]", argv[0]);
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    inicializar_gestor(path_config);
    tamanio_stick = atoi (argv[2]);
    memoria_datos_stick = malloc(tamanio_stick);

    if (memoria_datos_stick == NULL){
        log_error (logger_stick, "No se pudo reservar la memoria del espacio de usuario.");
        return EXIT_FAILURE;
    }
    
    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_stick, "Kernel Memory");
    
    if (socket_memoria == -1) {
        log_error(logger_stick, "No se pudo conectar a Kernel Memory. Cerrando Memory Stick...");
        exit(EXIT_FAILURE);
    }
    
    log_info(logger_stick, "## Conectado a Kernel Memory"); 

    t_paquete* handshake = crear_paquete();
    handshake -> codigo_operacion = CREACION_MSTICK;
    agregar_a_paquete (handshake, &tamanio_stick, sizeof(int));
    agregar_a_paquete (handshake, ip_escucha, strlen(ip_escucha) + 1);
    agregar_a_paquete (handshake, puerto_escucha, strlen(puerto_escucha) + 1);
    enviar_paquete (handshake, socket_memoria);
    eliminar_paquete (handshake);

    // NUEVO HILO: Escuchar a Kernel Memory
    int* socket_km_ptr = malloc(sizeof(int));
    *socket_km_ptr = socket_memoria;
    pthread_t hilo_km;
    pthread_create(&hilo_km, NULL, atender_kernel_memory, socket_km_ptr);
    pthread_detach(hilo_km);

    iniciar_servidor_modulo(puerto_escucha, logger_stick, "Memory Stick", atender_cliente_memory_stick);

    return 0;
}