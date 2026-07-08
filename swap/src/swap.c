#include <stdlib.h>
#include <stdio.h>

#include "swap_gestor.h"
#include "iniciar_conexiones_swap.h"
#include "utils.h"
#include "operaciones.h"


// VARIABLES GLOBALES
t_log* logger_swap;
t_config* config_swap;

char* ip_memoria;
char* puerto_memoria;

int file_size;
char* file_path;
int block_size;

int main(int argc, char* argv[]) {
    logger_swap = log_create("swap.log", "SWAP", 1, LOG_LEVEL_INFO);
    log_info(logger_swap, "Iniciando módulo SWAP...");

    if (argc < 2) {
        log_error(logger_swap, "Error: Falta indicar el path del archivo de configuracion.\n");
        return EXIT_FAILURE;
    }
    char* path_config = argv[1];
    inicializar_gestor(path_config);
    

    int socket_memoria = conectar_a_modulo(ip_memoria, puerto_memoria, logger_swap, "Kernel Memory");
    crear_archivo(socket_memoria);
   
    while (1) {
        int op = recibir_operacion(socket_memoria);
        if(op ==-1)
        {
            log_info(logger_swap, "Kernel Memory se desconectó. Cerrando SWAP limpiamente...");
            close(socket_memoria);
            config_destroy(config_swap);
            log_destroy(logger_swap);
            return EXIT_SUCCESS; 
        }
        switch (op)
        {
            case LEER_BLOQUE : 
            {
                t_list* paquete = recibir_paquete(socket_memoria);
                leer_bloque(paquete, socket_memoria);
                break;    
            }
            case ESCRIBIR_BLOQUE : 
            {
                t_list* paquete = recibir_paquete(socket_memoria);
                escribir_bloque(paquete, socket_memoria);
                break;
            }
            default:
            log_error(logger_swap, "Operación desconocida: %d", op);
            break;
        }


    }

    return 0;
}