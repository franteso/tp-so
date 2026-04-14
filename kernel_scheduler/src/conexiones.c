#include "conexiones.h"
#include "scheduler_gestor.h"      // Incluimos tu gestor para tener ip, puertos y el logger
#include "utils.h" // Incluimos las herramientas del cartero

#include <stdlib.h>


// Función que se repite varias veces. Esta abstraida en el utils para ahorrar código repetido
// int conectar_a_memoria(void) {
//     log_info(logger, "Intentando conectar a Kernel Memory en %s:%s...", ip_memoria, puerto_memoria);
    
//     // Llamamos a la función de utils que ya tenés hecha
//     int socket_memoria = crear_conexion(ip_memoria, puerto_memoria);
    
//     if (socket_memoria == -1) {
//         log_error(logger, "❌ Falló la conexión con Kernel Memory. Revisá si el módulo está prendido.");
//         // Si el Scheduler no se puede conectar a la memoria, no puede funcionar.
//         // Podrías descomentar la línea de abajo para que el programa aborte directamente:
//         // exit(EXIT_FAILURE); 
//     } else {
//         log_info(logger, "✅ Conectado a Kernel Memory exitosamente (Socket: %d)", socket_memoria);
//     }
    
//     return socket_memoria;
// }

int arrancar_servidor_scheduler(void) {
    log_info(logger_scheduler, "Levantando servidor del Scheduler en el puerto %s...", puerto_escucha);
    
    // Llamamos a tu función de utils para prender el servidor
    int socket_servidor = iniciar_servidor(puerto_escucha);
    
    if (socket_servidor == -1) {
        log_error(logger_scheduler, "❌ No se pudo iniciar el servidor. ¿El puerto %s está ocupado?", puerto_escucha);
        // exit(EXIT_FAILURE);
    } else {
        log_info(logger_scheduler, "✅ Servidor del Scheduler escuchando y listo para recibir clientes.");
    }
    
    return socket_servidor;
}