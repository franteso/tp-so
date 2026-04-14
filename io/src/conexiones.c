#include "conexiones.h"
#include "io_gestor.h"
#include "utils.h"

int conectar_a_kernel(void) {
    log_info(logger, "Intentando conectar al Kernel (Scheduler) en %s:%s...", ip_kernel, puerto_kernel);
    
    int socket_kernel = crear_conexion(ip_kernel, puerto_kernel);
    
    if (socket_kernel == -1) {
        log_error(logger, "❌ Falló la conexión con el Kernel. Revisá si el Scheduler está prendido.");
    } else {
        log_info(logger, "✅ Conectado al Kernel exitosamente (Socket: %d)", socket_kernel);
    }
    
    return socket_kernel;
}