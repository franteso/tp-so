
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include "cpu_gestor.h" 
#include <commons/string.h>
#include <stdbool.h>
#include <stdint.h>
#include "operaciones_cpu.h"

bool pc_modificado = false;

void ejecutar_proceso_en_cpu (int pid, int socket_kernel, int socket_memoria) {
    solicitar_contexto_a_memoria(pid, socket_memoria);

    bool interrumpir = false;
    while (!interrumpir) {
        char* instruccion = solicitar_instruccion_a_memoria(pid, contexto_actual->registros.PC, socket_memoria);
<<<<<<< HEAD
        
        if (instruccion == NULL) {
            log_error(logger_cpu, "Error al hacer Fetch de la instrucción.");
            break;
        }

        log_info(logger_cpu, "## PID: %d - FETCH - Program Counter: %d", pid, contexto_actual->registros.PC);

        // ETAPA 2: DECODE & EXECUTE
        ejecutar_instruccion(instruccion);

        if (!interrumpir) {
            actualizar_program_counter();
        }

        free(instruccion);
    }
=======

        log_info(logger_cpu, "## PID: %d - FETCH - Program Counter: %d", pid, contexto_actual->registros.PC);

        // decode/execute...

        if(!interrumpir){
            contexto_actual->registros.PC++;
        }

        free(instruccion);
    }

    
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))
}

void solicitar_contexto_a_memoria (int pid, int socket_memoria) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = OBTENER_CONTEXTO;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op != RESPUESTA_CONTEXTO) {
        return;
    }
    
    t_list* valores = recibir_paquete(socket_memoria);
    
    if (contexto_actual != NULL){
        free(contexto_actual);
        contexto_actual = NULL;
    }
    contexto_actual = malloc(sizeof(t_contexto_ejecucion));

    contexto_actual->pid = *(int*)list_get(valores, 0);
    void* reg_aux = list_get(valores, 1);
    memcpy(&(contexto_actual->registros), reg_aux, sizeof(t_registro));
    contexto_actual->tabla_segmentos = (t_list*)list_get(valores, 2);
    
    list_destroy(valores);
}

char* solicitar_instruccion_a_memoria (int pid, int pc, int socket_memoria) {
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = FETCH_INSTRUCCION;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(int));
    enviar_paquete(paquete, socket_memoria);

    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op != RESPUESTA_INSTRUCCION) {
        return NULL;
    }
    
    t_list* valores = recibir_paquete(socket_memoria);
    char* instruccion_recibida = (char*)list_get(valores, 0);
    char* instruccion_final = strdup(instruccion_recibida);
    
    list_destroy_and_destroy_elements(valores, free);
    return instruccion_final;
}

uint32_t obtener_valor_registro(char* registro) {
    if (strcmp(registro, "PC") == 0) return contexto_actual->registros.PC;
    if (strcmp(registro, "AX") == 0) return contexto_actual->registros.AX;
    if (strcmp(registro, "BX") == 0) return contexto_actual->registros.BX;
    if (strcmp(registro, "CX") == 0) return contexto_actual->registros.CX;
    if (strcmp(registro, "DX") == 0) return contexto_actual->registros.DX;
    if (strcmp(registro, "EAX") == 0) return contexto_actual->registros.EAX;
    if (strcmp(registro, "EBX") == 0) return contexto_actual->registros.EBX;
    if (strcmp(registro, "ECX") == 0) return contexto_actual->registros.ECX;
    if (strcmp(registro, "EDX") == 0) return contexto_actual->registros.EDX;
    if (strcmp(registro, "SI") == 0) return contexto_actual->registros.SI;
    if (strcmp(registro, "DI") == 0) return contexto_actual->registros.DI;

    log_error(logger_cpu, "Registro desconocido: %s", registro);
    return 0;
}

void setear_valor_registro(char* registro, uint32_t valor) {

    if (strcmp(registro, "PC") == 0) contexto_actual->registros.PC = valor;
    else if (strcmp(registro, "AX") == 0) contexto_actual->registros.AX = valor;
    else if (strcmp(registro, "BX") == 0) contexto_actual->registros.BX = valor;
    else if (strcmp(registro, "CX") == 0) contexto_actual->registros.CX = valor;
    else if (strcmp(registro, "DX") == 0) contexto_actual->registros.DX = valor;
    else if (strcmp(registro, "EAX") == 0) contexto_actual->registros.EAX = valor;
    else if (strcmp(registro, "EBX") == 0) contexto_actual->registros.EBX = valor;
    else if (strcmp(registro, "ECX") == 0) contexto_actual->registros.ECX = valor;
    else if (strcmp(registro, "EDX") == 0) contexto_actual->registros.EDX = valor;
    else if (strcmp(registro, "SI") == 0) contexto_actual->registros.SI = valor;
    else if (strcmp(registro, "DI") == 0) contexto_actual->registros.DI = valor;
    else log_error(logger_cpu, "Registro desconocido: %s", registro);
}

// DECODE + EXECUTE
void ejecutar_instruccion(char* instruccion) {
    if (instruccion == NULL) {
        log_error(logger_cpu, "No se puede ejecutar una instrucción NULL.");
        return;
    }

    char** partes = string_split(instruccion, " ");
    char* comando = partes[0];

<<<<<<< HEAD
    log_info(logger_cpu, "## PID: %d - Ejecutando: %s", contexto_actual->pid, instruccion);
=======
    log_info(
        logger_cpu,
        "## PID: %d - Ejecutando: %s",
        contexto_actual->pid,
        instruccion
    );
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))

    if (strcmp(comando, "NOOP") == 0) {
        // NOOP no hace nada, solo consume ciclo.
    }
    else if (strcmp(comando, "SET") == 0) {
        char* registro = partes[1];
        uint32_t valor = atoi(partes[2]);
        setear_valor_registro(registro, valor);
    }
    else if (strcmp(comando, "SUM") == 0) {
        char* registro_destino = partes[1];
        char* registro_origen = partes[2];
        uint32_t resultado = obtener_valor_registro(registro_destino) + obtener_valor_registro(registro_origen);
        setear_valor_registro(registro_destino, resultado);
    }
    else if (strcmp(comando, "SUB") == 0) {
        char* registro_destino = partes[1];
        char* registro_origen = partes[2];
        uint32_t resultado = obtener_valor_registro(registro_destino) - obtener_valor_registro(registro_origen);
        setear_valor_registro(registro_destino, resultado);
    }
    else if (strcmp(comando, "JNZ") == 0) {
        char* registro = partes[1];
        uint32_t instruccion_destino = atoi(partes[2]);
        uint32_t valor_registro = obtener_valor_registro(registro);

        if (valor_registro != 0) {
            pc_modificado = true;
            contexto_actual->registros.PC = instruccion_destino;
<<<<<<< HEAD
=======

            log_info(
                logger_cpu,
                "PID: %d - JNZ realizado. Nuevo PC: %d",
                contexto_actual->pid,
                instruccion_destino
            );
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))
        }
    }
    else if (strcmp(comando, "SLEEP") == 0) {
<<<<<<< HEAD
        // TODO: Enviar syscall al Kernel
    }
    else if (strcmp(comando, "EXIT") == 0) {
        // TODO: Devolver proceso al Kernel
=======
    uint32_t tiempo_sleep = atoi(partes[1]);

    // TODO:
    // Enviar syscall SLEEP al Kernel Scheduler
    // y devolver el proceso para que pase a BLOCK.

    log_info(
        logger_cpu,
        "PID: %d - SLEEP solicitado por %d milisegundos",
        contexto_actual->pid,
        tiempo_sleep
    );
}

else if (strcmp(comando, "WAIT") == 0) {
    char* recurso = partes[1];

    // TODO:
    // Enviar syscall WAIT al Kernel Scheduler
    // para solicitar el recurso correspondiente.

    log_info(
        logger_cpu,
        "PID: %d - WAIT solicitado para recurso: %s",
        contexto_actual->pid,
        recurso
    );
}

else if (strcmp(comando, "SIGNAL") == 0) {
    char* recurso = partes[1];

    // TODO:
    // Enviar syscall SIGNAL al Kernel Scheduler
    // para liberar el recurso correspondiente.

    log_info(
        logger_cpu,
        "PID: %d - SIGNAL solicitado para recurso: %s",
        contexto_actual->pid,
        recurso
    );
}

    else if (strcmp(comando, "EXIT") == 0) {
        // TODO:
        // Devolver proceso al Kernel Scheduler con motivo EXIT.

        log_info(
            logger_cpu,
            "PID: %d - EXIT solicitado",
            contexto_actual->pid
        );
>>>>>>> 7199940 (fix del compilado de la cpu, (contexto_actual pointer and fetch flow))
    }
    else {
        log_error(logger_cpu, "Instrucción no implementada todavía: %s", comando);
    }

    string_array_destroy(partes);
}

void actualizar_program_counter(void) {
    if (!pc_modificado) {
        contexto_actual->registros.PC++;
    }
    pc_modificado = false;
}