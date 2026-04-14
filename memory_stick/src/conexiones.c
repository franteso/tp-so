#include "conexiones.h"
#include "memorystick_gestor.h"
#include "utils.h" 

int arrancar_servidor_memory_stick(void) {
    log_info(logger, "Levantando servidor del Memory Stick en el puerto %s...", puerto_escucha);
    int socket_servidor = iniciar_servidor(puerto_escucha);
    
    if (socket_servidor == -1) {
        log_error(logger, "❌ No se pudo iniciar el servidor. ¿El puerto %s está ocupado?", puerto_escucha);
    } else {
        log_info(logger, "✅ Servidor del Memory Stick escuchando correctamente.");
    }
    return socket_servidor;
}

// 👇 La función para conectarse como cliente
int conectar_a_memoria(void) {
    log_info(logger, "Intentando conectar a Kernel Memory en %s:%s...", ip_memoria, puerto_memoria);
    int socket_memoria = crear_conexion(ip_memoria, puerto_memoria);
    
    if (socket_memoria == -1) {
        log_error(logger, "❌ Falló la conexión con Kernel Memory.");
    } else {
        log_info(logger, "✅ Conectado a Kernel Memory exitosamente (Socket: %d)", socket_memoria);
    }
    return socket_memoria;
}