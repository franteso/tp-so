#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "cpu_gestor.h"
#include "operaciones_cpu.h"
#include "iniciar_conexiones_cpu.h"
#include "utils.h"

// ─── VARIABLES GLOBALES ─────────────────────────────────────

t_log* logger_cpu;
t_config* config_cpu;
char* id_cpu;

char* ip_memoria;
char* puerto_memoria;
char* ip_scheduler;
char* puerto_scheduler;

int retardo_instruccion;
char* log_level;

int socket_memoria;
int socket_scheduler;

t_contexto_ejecucion* contexto_actual = NULL;



int main(int argc, char* argv[]) {

    logger_cpu = log_create("cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    log_info(logger_cpu, "Iniciando módulo CPU...");

    if (argc < 3) {
        log_error(logger_cpu, "Uso: ./bin/cpu [Archivo Config] [Identificador]");
        return EXIT_FAILURE;
    }

    char* path_config = argv[1];
    id_cpu = argv[2];
    log_info(logger_cpu, "Identificador: %s", id_cpu);

    inicializar_gestor(path_config);

    socket_memoria   = conectar_a_modulo(ip_memoria, puerto_memoria, logger_cpu, "Kernel Memory");
    socket_scheduler = conectar_a_modulo(ip_scheduler, puerto_scheduler, logger_cpu, "Kernel Scheduler");

    if (socket_memoria == -1 || socket_scheduler == -1) {
        log_error(logger_cpu, "No se pudo conectar a un módulo, exit");
        return EXIT_FAILURE;
    }

    log_info(logger_cpu, "CPU conectada a todos los módulos.");

    // Loop principal
    while (1) {
        int cod_op = recibir_operacion(socket_scheduler);
        if (cod_op == -1) {
            log_error(logger_cpu, "Se perdió la conexión con el scheduler.");
            break;
        }
        //Esto llamaria a una funcion que esta implementada en un archivo utils de cpu, eje despachar proceso o ciclo_instr
        if (cod_op == DESPACHAR_PROCESO) {
           //recibir pid
           // Ciclo de instrucción: fetch - decode/execute - check interrupt
           //mientras que no hayan interrupciones ...
           // FETCH
           // DECODE + EXECUTE
           // CHECK INTERRUPT
           // Devolver el proceso al scheduler
        }
    }

    return 0;
}
