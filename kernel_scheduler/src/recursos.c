#include "recursos.h"
#include "scheduler_gestor.h"
#include "corto_plazo.h"
#include "colas_estados.h"
#include "utils.h"
#include "iniciar_conexiones_kernel_scheduler.h"
#include <commons/string.h>
#include <stdlib.h>
#include "mediano_plazo.h"

t_dictionary* tabla_recursos;
pthread_mutex_t mutex_tabla_recursos;

void inicializar_gestor_recursos() {
    tabla_recursos = dictionary_create();
    pthread_mutex_init(&mutex_tabla_recursos, NULL);
}

void crear_recurso(char* nombre_recurso) {
    t_recurso* nuevo_recurso = malloc(sizeof(t_recurso));
    nuevo_recurso->pcb_propietario = NULL;
    nuevo_recurso->cola_bloqueados = queue_create();
    pthread_mutex_init(&(nuevo_recurso->mutex_interno), NULL);

    pthread_mutex_lock(&mutex_tabla_recursos);
    if (dictionary_has_key(tabla_recursos, nombre_recurso)) {
        log_warning(logger_scheduler, "Se intentó crear el Mutex '%s' pero ya existía. Ignorando.", nombre_recurso);
        pthread_mutex_unlock(&mutex_tabla_recursos);
        // Liberar el recurso que se allocó pero no se va a usar
        queue_destroy(nuevo_recurso->cola_bloqueados);
        pthread_mutex_destroy(&nuevo_recurso->mutex_interno);
        free(nuevo_recurso);
        return;
    }
    dictionary_put(tabla_recursos, nombre_recurso, nuevo_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);
    
    log_info(logger_scheduler, "Recurso '%s' inicializado en el sistema.", nombre_recurso);
}

void lock_recurso(char* nombre_recurso, int socket_cpu) {
    char* key = string_itoa(socket_cpu);
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    t_pcb* pcb_solicitante = (t_pcb*) dictionary_get(cpus_ocupadas, key); 
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
    free(key);

    pthread_mutex_lock(&mutex_tabla_recursos);
    t_recurso* recurso = dictionary_get(tabla_recursos, nombre_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);

    if (recurso == NULL) {
        log_error(logger_scheduler, "El recurso '%s' no existe. Abortando.", nombre_recurso);
        procesar_fin_proceso(socket_cpu, "INVALID_RESOURCE");
        return;
    }

    pthread_mutex_lock(&(recurso->mutex_interno));

    if (recurso->pcb_propietario == NULL) {
        recurso->pcb_propietario = pcb_solicitante;
        log_info(logger_scheduler, "## (%d) Toma el Mutex %s", pcb_solicitante->pid, nombre_recurso);
        devolver_proceso_a_cpu(pcb_solicitante, socket_cpu);

    } else {
        if (pcb_solicitante->prioridad < recurso->pcb_propietario->prioridad) {
            uint32_t prio_ant = recurso->pcb_propietario->prioridad;
            recurso->pcb_propietario->prioridad = pcb_solicitante->prioridad;
            log_info(logger_scheduler, "## %d Cambio de prioridad: %d - %d", 
                     recurso->pcb_propietario->pid, prio_ant, recurso->pcb_propietario->prioridad);
            reubicar_en_ready(recurso->pcb_propietario, prio_ant);
        }

        t_pcb* pcb_bloqueado = obtener_pcb_por_socket(socket_cpu); 
        t_estado estado_anterior = pcb_bloqueado->estado;
        pcb_bloqueado->estado = BLOCK;
        pcb_bloqueado->id_bloqueo++;
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado BLOCK (Bloqueado por Mutex: %s)", 
                 pcb_bloqueado->pid, estado_a_string(estado_anterior), nombre_recurso);

        queue_push(recurso->cola_bloqueados, pcb_bloqueado);
        registrar_cpu_libre(socket_cpu);

        t_args_suspension_mutex* args_susp = malloc(sizeof(t_args_suspension_mutex));
        args_susp->pid_a_vigilar = pcb_bloqueado->pid;
        args_susp->id_bloqueo = pcb_bloqueado->id_bloqueo;
        args_susp->nombre_mutex = string_duplicate(nombre_recurso);
        // NO se liberan aquí: el hilo cronometro_suspension_mutex
        // es el responsable de liberar args_susp->nombre_mutex y args_susp al terminar.

        pthread_t hilo_suspension;
        pthread_create(&hilo_suspension, NULL, cronometro_suspension_mutex, args_susp);
        pthread_detach(hilo_suspension);
    }

    pthread_mutex_unlock(&(recurso->mutex_interno));
}

void unlock_recurso(char* nombre_recurso, int socket_cpu) {
    char* key = string_itoa(socket_cpu);
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    t_pcb* pcb_liberador = (t_pcb*) dictionary_get(cpus_ocupadas, key);
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
    free(key);

    pthread_mutex_lock(&mutex_tabla_recursos);
    t_recurso* recurso = dictionary_get(tabla_recursos, nombre_recurso);
    pthread_mutex_unlock(&mutex_tabla_recursos);

    if (recurso == NULL) {
        log_error(logger_scheduler, "El recurso '%s' no existe.", nombre_recurso);
        procesar_fin_proceso(socket_cpu, "INVALID_RESOURCE");
        return;
    }

    pthread_mutex_lock(&(recurso->mutex_interno));

    if (recurso->pcb_propietario == NULL || recurso->pcb_propietario->pid != pcb_liberador->pid) {
        pthread_mutex_unlock(&(recurso->mutex_interno)); 
        log_error(logger_scheduler, "PID %d intentó liberar Mutex '%s' que no posee. Abortando.", pcb_liberador->pid, nombre_recurso);
        procesar_fin_proceso(socket_cpu, "ILLEGAL_OPERATION");
        return;
    }

    if (pcb_liberador != NULL && pcb_liberador->prioridad != pcb_liberador->prioridad_original) {
        uint32_t prio_ant = pcb_liberador->prioridad;
        pcb_liberador->prioridad = pcb_liberador->prioridad_original;
        
        log_info(logger_scheduler, "## %d Cambio de prioridad: %d - %d", 
                 pcb_liberador->pid, prio_ant, pcb_liberador->prioridad);
    }
    
    if (pcb_liberador != NULL) {
        log_info(logger_scheduler, "## (%d) Libera el Mutex %s", pcb_liberador->pid, nombre_recurso); 
    }

    if (queue_is_empty(recurso->cola_bloqueados)) {
        recurso->pcb_propietario = NULL;
    } else {
        t_pcb* pcb_desbloqueado = NULL;
        t_list* lista_bloqueados = recurso->cola_bloqueados->elements;
        
        // Buscar primero uno que ya esté en RAM (BLOCK)
        for(int i = 0; i < list_size(lista_bloqueados); i++) {
            t_pcb* p = list_get(lista_bloqueados, i);
            if (p->estado == BLOCK) {
                pcb_desbloqueado = list_remove(lista_bloqueados, i);
                break;
            }
        }
        
        // Si todos están en Swap, sacamos al primero de la fila
        if (pcb_desbloqueado == NULL) {
            pcb_desbloqueado = (t_pcb*) queue_pop(recurso->cola_bloqueados);
        }

        recurso->pcb_propietario = pcb_desbloqueado; 
        
        if (pcb_desbloqueado->estado == SUSP_BLOCK) {
            desencolar_de_susp_block_por_pid(pcb_desbloqueado->pid);
            encolar_en_susp_ready(pcb_desbloqueado);
        } else {
            encolar_en_ready(pcb_desbloqueado); 
        }
    }

    pthread_mutex_unlock(&(recurso->mutex_interno));

    devolver_proceso_a_cpu(pcb_liberador, socket_cpu);
}
void destruir_recurso(void* elemento) {
    t_recurso* recurso = (t_recurso*) elemento;
    queue_destroy(recurso->cola_bloqueados); 
    pthread_mutex_destroy(&(recurso->mutex_interno)); 
    free(recurso); 
}


void liberar_gestor_recursos() {
    pthread_mutex_destroy(&mutex_tabla_recursos);
    dictionary_destroy_and_destroy_elements(tabla_recursos, destruir_recurso);    
    log_info(logger_scheduler, "Gestor de recursos destruido correctamente.");
}

void liberar_mutex_retenidos_por_pid(uint32_t pid_buscado) {
    pthread_mutex_lock(&mutex_tabla_recursos);
    
    t_list* claves = dictionary_keys(tabla_recursos);

    for (int i = 0; i < list_size(claves); i++) {
        char* nombre_recurso = list_get(claves, i);
        t_recurso* recurso = dictionary_get(tabla_recursos, nombre_recurso);
        pthread_mutex_lock(&(recurso->mutex_interno));
        
        if (recurso->pcb_propietario != NULL && recurso->pcb_propietario->pid == pid_buscado) {
            log_warning(logger_scheduler, "Liberando forzosamente Mutex '%s' retenido por el proceso muerto PID %d", nombre_recurso, pid_buscado);
            if (queue_is_empty(recurso->cola_bloqueados)) {
                recurso->pcb_propietario = NULL; 
            } else {
                t_pcb* pcb_desbloqueado = (t_pcb*) queue_pop(recurso->cola_bloqueados);
                recurso->pcb_propietario = pcb_desbloqueado; 
                log_info(logger_scheduler, "El Mutex '%s' se le asigna al PID %d que estaba en espera", nombre_recurso, pcb_desbloqueado->pid);
                encolar_en_ready(pcb_desbloqueado); 
            }
        }
        pthread_mutex_unlock(&(recurso->mutex_interno));
    }

    list_destroy(claves);
    pthread_mutex_unlock(&mutex_tabla_recursos);
}