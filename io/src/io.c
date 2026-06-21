#include <stdlib.h>
#include <stdio.h>
#include "io_gestor.h"
#include "iniciar_conexiones_io.h"
#include "io_operaciones.h"
#include "utils.h"

// VARIABLES GLOBALES
t_log*    logger_io;
t_config* config;

char* ip_scheduler;
char* puerto_scheduler;
char* tipo_io;
char* log_level;


int main(int argc, char* argv[]) 
{
    logger_io = log_create("io.log", "I/O", 1, LOG_LEVEL_INFO);

    if (argc < 3) 
    {
        log_error(logger_io, "Uso: %s [Archivo Config] [Tipo]", argv[0]);
        return EXIT_FAILURE;
    }

    inicializar_gestor(argv[1]);
    tipo_io = argv[2];

    int socket_kernel = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_io, "Kernel Scheduler");
    if (socket_kernel == -1) 
    {
        log_error(logger_io, "No se puede operar sin conexión al Kernel. Abortando.");
        return EXIT_FAILURE;
    }
    log_info(logger_io, "## Conectado a Kernel Scheduler");

    op_code handshake_id;
    if (strcmp(tipo_io, "SLEEP") == 0) {
        handshake_id = HANDSHAKE_IO_SLEEP;
    } else if (strcmp(tipo_io, "STDIN") == 0) {
        handshake_id = HANDSHAKE_IO_STDIN;
    } else if (strcmp(tipo_io, "STDOUT") == 0) {
        handshake_id = HANDSHAKE_IO_STDOUT;
    } else {
        log_error(logger_io, "Tipo de IO no válido: %s", tipo_io);
        return EXIT_FAILURE;
    }

 
    t_paquete* paquete_handshake = crear_paquete();
    paquete_handshake->codigo_operacion = handshake_id;
    enviar_paquete(paquete_handshake, socket_kernel);
    eliminar_paquete(paquete_handshake);
    // ------------------------------------------

    while (1) 
    {
        int operacion = recibir_operacion(socket_kernel);
        if (operacion == -1) 
        {
            log_error(logger_io, "Kernel Scheduler desconectado. Cerrando.");
            exit(EXIT_FAILURE);
        }

        switch (operacion) 
        {
            case IO_REQUEST_SLEEP:  ejecutar_sleep(socket_kernel);  break;
            case IO_REQUEST_STDIN:  ejecutar_stdin(socket_kernel);  break;
            case IO_REQUEST_STDOUT: ejecutar_stdout(socket_kernel); break;
            default:
                log_error(logger_io, "Operación desconocida: %d", operacion);
                break;
        }
    }

    return 0;
}