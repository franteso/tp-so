#include "iniciar_conexiones_memory_stick.h"
#include "memorystick_gestor.h"
#include <commons/string.h>
#include "utils.h" 


void inicializar_gestor(char* path_config) {

    config_stick = config_create(path_config);
    if (config_stick == NULL) {
        log_error(logger_stick, "No se encontró el archivo memory_stick.config");
        exit(EXIT_FAILURE); 
    }

    puerto_escucha = config_get_string_value(config_stick, "PUERTO_ESCUCHA");
    ip_memoria     = config_get_string_value(config_stick, "IP_MEMORIA");     
    puerto_memoria = config_get_string_value(config_stick, "PUERTO_MEMORIA"); 
    ip_escucha = config_get_string_value (config_stick, "IP_ESCUCHA");
    memory_delay = config_get_int_value(config_stick, "MEMORY_DELAY");

    log_info(logger_stick, "Configuración cargada correctamente.");
}

void procesar_peticion_memoria(int op_code, int socket_cliente) {
    switch (op_code){
        case LEER_MEMORIA:
        {
            t_list* paquete = recibir_paquete(socket_cliente);
            int offset_recibido = *(int*)list_get(paquete, 0);
            int tamanio_recibido = *(int*)list_get(paquete, 1);
            usleep (memory_delay * 1000);
            void* datos_leidos = malloc(tamanio_recibido);

            memcpy (datos_leidos, memoria_datos_stick + offset_recibido, tamanio_recibido);

            uint32_t valor_leido_log = 0;
            memcpy(&valor_leido_log, datos_leidos, tamanio_recibido <= 4 ? tamanio_recibido : 4);
            log_info(logger_stick, "## LECTURA - Offset: %d - Tamaño: %d bytes - Valor: %u", offset_recibido, tamanio_recibido, valor_leido_log);

            t_paquete* respuesta_lectura = crear_paquete();
            respuesta_lectura -> codigo_operacion = RESPUESTA_OK;
            agregar_a_paquete (respuesta_lectura, datos_leidos, tamanio_recibido);
            enviar_paquete (respuesta_lectura, socket_cliente);
            eliminar_paquete (respuesta_lectura);

            free (datos_leidos);
            list_destroy_and_destroy_elements (paquete, free);
            break;
        }
        case ESCRIBIR_MEMORIA:
        {
            t_list* paquete = recibir_paquete(socket_cliente);
            int offset_recibido = *(int*)list_get(paquete, 0);
            int tamanio_recibido = *(int*)list_get(paquete, 1);
            void* datos_a_escribir = list_get(paquete, 2);
            usleep(memory_delay * 1000);

            memcpy (memoria_datos_stick + offset_recibido, datos_a_escribir, tamanio_recibido);

            uint32_t valor_escrito_log = 0;
            memcpy(&valor_escrito_log, datos_a_escribir, tamanio_recibido <= 4 ? tamanio_recibido : 4);
            log_info(logger_stick, "## ESCRITURA - Offset: %d - Tamaño: %d bytes - Valor: %u", offset_recibido, tamanio_recibido, valor_escrito_log);

            t_paquete* respuesta_escritura = crear_paquete();
            respuesta_escritura -> codigo_operacion = RESPUESTA_OK;
            enviar_paquete (respuesta_escritura, socket_cliente);
            eliminar_paquete (respuesta_escritura);

            list_destroy_and_destroy_elements (paquete, free);
            break;
        }
        default:
            log_warning(logger_stick, "Operacion desconocida: %d", op_code);
            break;
    }
}

void* atender_kernel_memory(void* arg) {
    int socket_memoria = *(int*)arg;
    free(arg);

    log_info(logger_stick, "Escuchando peticiones de Kernel Memory...");

    while(1) {
        int op_code = recibir_operacion(socket_memoria);

        if (op_code == -1){
            log_warning(logger_stick, "Kernel Memory se desconecto. Cerrando conexion...");
            if (memoria_datos_stick != NULL) {
            free(memoria_datos_stick);
            }
            config_destroy(config_stick);
            log_destroy(logger_stick);
            exit(EXIT_FAILURE);
        }

        procesar_peticion_memoria(op_code, socket_memoria);
    }
    return NULL;
}

void* atender_cliente_memory_stick(void* arg) {
    int socket_cliente = *(int*)arg;
    free(arg);

    int op_code_hs = recibir_operacion(socket_cliente);
    if (op_code_hs != HANDSHAKE_CPU) {
        log_error(logger_stick, "Esperaba HANDSHAKE_CPU, recibí: %d", op_code_hs);
        close(socket_cliente);
        return NULL;
    }
    t_list* paquete_hs_cpu = recibir_paquete(socket_cliente);
    char* id_cpu = string_duplicate((char*)list_get(paquete_hs_cpu, 0));
    log_info(logger_stick, "## CPU %s conectada", id_cpu);
    list_destroy_and_destroy_elements(paquete_hs_cpu, free);

    while(1) {
        int op_code = recibir_operacion(socket_cliente);

        if (op_code == -1){
            log_warning (logger_stick, "El cliente se desconecto del Memory Stick. Cerrando conexion...");
            free(id_cpu);
            close (socket_cliente);
            return NULL;
        }
        log_info(logger_stick,"operacion pedida por la cpu, ID: %s", id_cpu);
        procesar_peticion_memoria(op_code, socket_cliente);
    }

    log_info(logger_stick, "Finalizando atención del cliente en socket %d", socket_cliente);
    return NULL;
}