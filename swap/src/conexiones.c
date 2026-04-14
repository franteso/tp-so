#include "conexiones.h"
#include "swap_gestor.h"
#include "utils.h"

int conectar_a_memoria(void) {
    log_info(logger, "Intentando conectar a Kernel Memory en %s:%s...", ip_memoria, puerto_memoria);
    
    int socket_memoria = crear_conexion(ip_memoria, puerto_memoria);
    
    if (socket_memoria == -1) {
        log_error(logger, "❌ Falló la conexión con Kernel Memory. ¿Está prendida?");
    } else {
        log_info(logger, "✅ Conectado a Kernel Memory exitosamente (Socket: %d)", socket_memoria);
    }
    
    return socket_memoria;
}