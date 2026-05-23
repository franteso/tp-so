#include "recursos.h"
#include "scheduler_gestor.h"
#include "corto_plazo.h"
#include "colas_estados.h"
#include "utils.h"
#include <commons/string.h>
#include <stdlib.h>

// Diccionario global y su candado
t_dictionary* tabla_recursos;
pthread_mutex_t mutex_tabla_recursos;

void inicializar_gestor_recursos() {
    tabla_recursos = dictionary_create();
    pthread_mutex_init(&mutex_tabla_recursos, NULL);
}

void crear_recurso(char* nombre_recurso) {
    t_recurso* nuevo_recurso = malloc(sizeof(t_recurso));
    nuevo_recurso->pid_propietario = -1; // -1 significa que está libre
    nuevo_recurso->cola_bloqueados = queue_create();
    pthread_mutex_init(&(nuevo_recurso->mutex_interno), NULL);

    pthread_mutex_lock(&mutex_tabla_recursos);
    dictionary_put(tabla_recursos, nombre_recurso, nuevo_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);
    
    log_info(logger_scheduler, "Recurso '%s' inicializado en el sistema.", nombre_recurso);
}

void lock_recurso(char* nombre_recurso, int socket_cpu) {
    // 1. Buscamos el recurso
    pthread_mutex_lock(&mutex_tabla_recursos);
    t_recurso* recurso = dictionary_get(tabla_recursos, nombre_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);

    if (recurso == NULL) {
        log_error(logger_scheduler, "El recurso '%s' no existe.", nombre_recurso);
        // (En el futuro, podrías mandar un paquete abortando el proceso por pedir algo que no existe)
        return;
    }

    pthread_mutex_lock(&(recurso->mutex_interno));

    if (recurso->pid_propietario == -1) {
        // EL RECURSO ESTÁ LIBRE
        
        // Buscamos quién lo pidió
        char* key = string_itoa(socket_cpu);
        pthread_mutex_lock(&mutex_cpus_ocupadas);
        t_pcb* pcb_solicitante = (t_pcb*) dictionary_get(cpus_ocupadas, key); 
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        free(key);

        recurso->pid_propietario = pcb_solicitante->pid;
        log_info(logger_scheduler, "## (%d) Toma el Mutex %s", pcb_solicitante->pid, nombre_recurso);
        // Le mandamos OK a la CPU para que pase a la siguiente instrucción
        t_paquete* ok = crear_paquete();
        ok->codigo_operacion = RESPUESTA_OK;
        enviar_paquete(ok, socket_cpu);
        eliminar_paquete(ok);

    } else {
        // EL RECURSO ESTÁ OCUPADO 
        
        // se saca de la CPU
        t_pcb* pcb_bloqueado = obtener_pcb_por_socket(socket_cpu); 
        
        t_estado estado_anterior = pcb_bloqueado->estado;
        pcb_bloqueado->estado = BLOCK;
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado BLOCK (Bloqueado por Mutex: %s)", 
                 pcb_bloqueado->pid, estado_a_string(estado_anterior), nombre_recurso);

        // lo mandamos a dormir a la fila del recurso
        queue_push(recurso->cola_bloqueados, pcb_bloqueado);
        
        // cpu queda libre, se le avisa al dispatcher para que mande a otro de READY
        registrar_cpu_libre(socket_cpu);
    }

    pthread_mutex_unlock(&(recurso->mutex_interno));
}

void unlock_recurso(char* nombre_recurso, int socket_cpu) {
    // 1. Buscamos el recurso
    pthread_mutex_lock(&mutex_tabla_recursos);
    t_recurso* recurso = dictionary_get(tabla_recursos, nombre_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);

    if (recurso == NULL) {
        log_error(logger_scheduler, "El recurso '%s' no existe.", nombre_recurso);
        return;
    }

    pthread_mutex_lock(&(recurso->mutex_interno));
    
    if (queue_is_empty(recurso->cola_bloqueados)) {
    
        recurso->pid_propietario = -1;
        
        char* key = string_itoa(socket_cpu);
        pthread_mutex_lock(&mutex_cpus_ocupadas);
        t_pcb* pcb_liberador = (t_pcb*) dictionary_get(cpus_ocupadas, key);
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        free(key);

        if(pcb_liberador != NULL) {
            log_info(logger_scheduler, "## (%d) Libera el Mutex %s", pcb_liberador->pid, nombre_recurso); // LOG Obligatorio
        }

    } else {
        // Hay alguien esperando. Se lo pasamos y lo despertamos.
        t_pcb* pcb_desbloqueado = (t_pcb*) queue_pop(recurso->cola_bloqueados);
        recurso->pid_propietario = pcb_desbloqueado->pid;

        char* key = string_itoa(socket_cpu);
        pthread_mutex_lock(&mutex_cpus_ocupadas);
        t_pcb* pcb_liberador = (t_pcb*) dictionary_get(cpus_ocupadas, key);
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        free(key);

        if(pcb_liberador != NULL) {
            log_info(logger_scheduler, "## (%d) Libera el Mutex %s", pcb_liberador->pid, nombre_recurso); // LOG Obligatorio
        }
        
        //esta función tuya ya le cambia el estado, loguea y avisa al semáforo
        encolar_en_ready(pcb_desbloqueado); 
    }

    pthread_mutex_unlock(&(recurso->mutex_interno));

    // El proceso que hizo el UNLOCK sigue ejecutando, le mandamos el OK a la CPU
    t_paquete* ok = crear_paquete();
    ok->codigo_operacion = RESPUESTA_OK;
    enviar_paquete(ok, socket_cpu);
    eliminar_paquete(ok);
}

void destruir_recurso(void* elemento) {
    t_recurso* recurso = (t_recurso*) elemento;
    queue_destroy(recurso->cola_bloqueados); // Destruimos la cola interna
    pthread_mutex_destroy(&(recurso->mutex_interno)); // Destruimos su candado
    free(recurso); // Liberamos la estructura
}


void liberar_gestor_recursos() {
    pthread_mutex_destroy(&mutex_tabla_recursos);
    
    // Le pasamos el nombre de la función auxiliar que creamos arriba
    dictionary_destroy_and_destroy_elements(tabla_recursos, destruir_recurso);
    
    log_info(logger_scheduler, "Gestor de recursos destruido correctamente.");
}