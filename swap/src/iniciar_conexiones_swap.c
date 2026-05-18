#include "iniciar_conexiones_swap.h"
#include "swap_gestor.h"
#include "utils.h"
#include <fcntl.h> 
#include <unistd.h>


void inicializar_gestor(char* path_config) {

    config_swap = config_create(path_config);
    if (config_swap == NULL) {
        log_error(logger_swap, "No se encontró el archivo de configuración: %s", path_config);
        exit(EXIT_FAILURE);
    }
    ip_memoria      = config_get_string_value(config_swap, "IP_MEMORIA");
    puerto_memoria  = config_get_string_value(config_swap, "PUERTO_MEMORIA");
    file_path  = config_get_string_value(config_swap, "SWAP_FILE_PATH");
    file_size  = config_get_int_value(config_swap,    "SWAP_FILE_SIZE");
    block_size = config_get_int_value(config_swap,    "BLOCK_SIZE");

    log_info(logger_swap,"Configuración cargada: SWAP_FILE_PATH=%s | SWAP_FILE_SIZE=%d | BLOCK_SIZE=%d",file_path, file_size, block_size);
}

void crear_archivo(char* file_path, int file_size, int socket )
{
    int fd = open(file_path, O_CREAT | O_RDWR, 0644);
    ftruncate(fd, (off_t)file_size);
    close(fd);
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = HANDSHAKE_SWAP;
    agregar_a_paquete(paquete, &file_path, sizeof(int));
    agregar_a_paquete(paquete, &file_size, sizeof(int));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

}