#include "conexiones.h"
#include "io_gestor.h"
#include "utils.h"

void inicializar_gestor(char* config_path) {
    config = config_create(config_path);
    if (config == NULL) {
        log_error(logger_io, "No se encontró el archivo de configuración");
        exit(EXIT_FAILURE);
    }
    ip_scheduler     = config_get_string_value(config, "IP_SCHEDULER");
    puerto_scheduler = config_get_string_value(config, "PUERTO_SCHEDULER");
    log_level        = config_get_string_value(config, "LOG_LEVEL");

    log_info(logger_io, "Configuración cargada correctamente.");
}

void ejecutar_sleep(int socket_kernel) {
    t_list* args    = recibir_paquete(socket_kernel);
    uint32_t pid    = *(uint32_t*) list_get(args, 0);
    uint32_t tiempo = *(uint32_t*) list_get(args, 1);

    log_info(logger_io, "## PID: %d - Inicio de IO", pid);
    log_info(logger_io, "## PID: %d - Haciendo sleep por %d milisegundos.", pid, tiempo);

    usleep(tiempo * 1000);

    log_info(logger_io, "## PID: %d - Fin de IO", pid);

    t_paquete* respuesta = crear_paquete();
    respuesta->codigo_operacion = IO_FINISHED;
    agregar_a_paquete(respuesta, &pid, sizeof(uint32_t));
    enviar_paquete(respuesta, socket_kernel);
    eliminar_paquete(respuesta);

    list_destroy_and_destroy_elements(args, free);
}

void ejecutar_stdout(int socket_kernel) {
    t_list* args     = recibir_paquete(socket_kernel);
    uint32_t pid     = *(uint32_t*) list_get(args, 0);
    char*  contenido = (char*)      list_get(args, 1);

    log_info(logger_io, "## PID: %d - Inicio de IO", pid);
    log_info(logger_io, "## PID: %d - %s", pid, contenido);
    log_info(logger_io, "## PID: %d - Fin de IO", pid);

    t_paquete* respuesta = crear_paquete();
    respuesta->codigo_operacion = IO_FINISHED;
    agregar_a_paquete(respuesta, &pid, sizeof(uint32_t));
    enviar_paquete(respuesta, socket_kernel);
    eliminar_paquete(respuesta);

    list_destroy_and_destroy_elements(args, free);
}

void ejecutar_stdin(int socket_kernel) {
    t_list* args      = recibir_paquete(socket_kernel);
    uint32_t pid      = *(uint32_t*) list_get(args, 0);
    uint32_t tamanio  = *(uint32_t*) list_get(args, 1);

    log_info(logger_io, "## PID: %d - Inicio de IO", pid);
    log_info(logger_io, "## PID: %d - Ingrese %d caracteres:", pid, tamanio);

    // Leer input del usuario
    char* buffer = malloc(tamanio);
    memset(buffer, '\0', tamanio);

    char*  linea = NULL;
    size_t len   = 0;
    getline(&linea, &len, stdin);

    // Sacar el \n y copiar hasta tamanio bytes
    size_t leido = strlen(linea);
    if (leido > 0 && linea[leido - 1] == '\n') {
        linea[--leido] = '\0';
    }
    memcpy(buffer, linea, leido < tamanio ? leido : tamanio);
    free(linea);

    log_info(logger_io, "## PID: %d - Fin de IO", pid);

    // Devolver pid + bytes leídos al Kernel para que los escriba en memoria
    t_paquete* respuesta = crear_paquete();
    respuesta->codigo_operacion = IO_FINISHED;
    agregar_a_paquete(respuesta, &pid,    sizeof(uint32_t));
    agregar_a_paquete(respuesta, buffer,  tamanio);
    enviar_paquete(respuesta, socket_kernel);
    eliminar_paquete(respuesta);

    free(buffer);
    list_destroy_and_destroy_elements(args, free);
}