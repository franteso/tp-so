#include "operaciones.h"
#include "swap_gestor.h"

#include <fcntl.h>
#include <unistd.h>
#include <string.h>

void escribir_bloque(t_list* datos, int socket)
{
    int idbloque    = *(int*)list_get(datos, 0);
    void* content   =        list_get(datos, 1);

    // LOG OBLIGATORIO
    log_info(logger_swap, "## Escritura del bloque: %d", idbloque);

    int offset = idbloque * block_size;  

    int fd = open(file_path, O_WRONLY);
    lseek(fd, offset, SEEK_SET);
    write(fd, content, block_size);
    close(fd);

    int ok = 1;
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = RESPUESTA_OK;       
    agregar_a_paquete(paquete, &ok, sizeof(int));
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

    list_destroy_and_destroy_elements(datos, free); 
}

void leer_bloque(t_list* datos, int socket)
{
    int idbloque = *(int*)list_get(datos, 0);

    log_info(logger_swap, "## Lectura del bloque: %d", idbloque);

    int offset = idbloque * block_size;  
    void* contenido = malloc(block_size);
    int fd = open(file_path, O_RDONLY);
    lseek(fd, offset, SEEK_SET);
    read(fd, contenido, block_size);
    close(fd);

    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = RESPUESTA_BLOQUE;   
    agregar_a_paquete(paquete, contenido, block_size);
    enviar_paquete(paquete, socket);
    eliminar_paquete(paquete);

    free(contenido);
    list_destroy_and_destroy_elements(datos, free); 
}
