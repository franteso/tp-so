#include "colas_estados.h"
#include "scheduler_gestor.h"
#include "manejo_pcb.h"
#include "corto_plazo.h"
#include <stdlib.h>
#include <commons/string.h>

t_queue* cola_new;
t_queue** colas_ready_multinivel = NULL;
int cantidad_niveles_prioridad = 0;

t_queue* cola_block_sleep;
t_queue* cola_block_stdin;
t_queue* cola_block_stdout;
t_queue* cola_susp_block;
t_queue* cola_susp_ready;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;
pthread_mutex_t mutex_susp_block;
pthread_mutex_t mutex_susp_ready;
pthread_mutex_t mutex_block_sleep;
pthread_mutex_t mutex_block_stdin;
pthread_mutex_t mutex_block_stdout;

sem_t sem_procesos_new;
sem_t sem_procesos_ready;

const char* estado_a_string(t_estado estado) {
    switch (estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case EXEC: return "EXEC";
        case BLOCK: return "BLOCK";
        case SUSP_BLOCK: return "SUSP_BLOCK";
        case SUSP_READY: return "SUSP_READY";
        case EXIT: return "EXIT";
        default: return "UNKNOWN";
    }
}

void inicializar_colas() {
    cola_new = queue_create();
    
    cantidad_niveles_prioridad = string_array_size(queues_algorithms);
    colas_ready_multinivel = malloc(sizeof(t_queue*) * cantidad_niveles_prioridad);
    
    for(int i = 0; i < cantidad_niveles_prioridad; i++) {
        // se crea una cola por cada nivel de prioridad
        colas_ready_multinivel[i] = queue_create();
    }

    cola_susp_block = queue_create();
    cola_susp_ready = queue_create();
    cola_block_sleep = queue_create();
    cola_block_stdin = queue_create();
    cola_block_stdout = queue_create();

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_susp_block, NULL);
    pthread_mutex_init(&mutex_susp_ready, NULL);
    pthread_mutex_init(&mutex_block_sleep, NULL);
    pthread_mutex_init(&mutex_block_stdin, NULL);
    pthread_mutex_init(&mutex_block_stdout, NULL);

    sem_init(&sem_procesos_new, 0, 0);
    sem_init(&sem_procesos_ready, 0, 0);
}


void encolar_en_new(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = NEW; 

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);
    
    if (estado_anterior != NEW) {
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
                 pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado)); 
    }
    sem_post(&sem_procesos_new);
}

t_pcb* desencolar_de_new() {
    pthread_mutex_lock(&mutex_cola_new);
    t_pcb* pcb = (t_pcb*) queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);
    
    return pcb;
}


void encolar_en_ready(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = READY; 

    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(colas_ready_multinivel[pcb->prioridad], pcb);
    pthread_mutex_unlock(&mutex_cola_ready);
    
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado));

    sem_post(&sem_procesos_ready);

    // Evaluamos si este proceso que acaba de entrar debe desalojar a alguien
    evaluar_desalojo(pcb);
}

void encolar_al_principio_ready(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_cola_ready);

    list_add_in_index(colas_ready_multinivel[pcb->prioridad]->elements, 0, pcb);
    
    t_estado estado_anterior = pcb->estado;
    pcb->estado = READY;
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado READY (VIP por Compactación)", pcb->pid, estado_a_string(estado_anterior));

    pthread_mutex_unlock(&mutex_cola_ready);
    sem_post(&sem_procesos_ready);
}

t_pcb* desencolar_de_ready() {
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* pcb = NULL;
    
    // Recorremos las colas desde la prioridad 0 (más alta) hasta la N (más baja)
    for(int i = 0; i < cantidad_niveles_prioridad; i++) {
        if(!queue_is_empty(colas_ready_multinivel[i])) {
            pcb = (t_pcb*) queue_pop(colas_ready_multinivel[i]);
            break; // Encontramos al proceso más prioritario, cortamos el loop
        }
    }
    pthread_mutex_unlock(&mutex_cola_ready);
    
    return pcb;
}

void encolar_en_susp_block(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = SUSP_BLOCK; 
    pthread_mutex_lock(&mutex_susp_block);
    queue_push(cola_susp_block, pcb);
    pthread_mutex_unlock(&mutex_susp_block);
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado));
}

void encolar_en_susp_ready(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = SUSP_READY; 
    pthread_mutex_lock(&mutex_susp_ready);
    queue_push(cola_susp_ready, pcb);
    pthread_mutex_unlock(&mutex_susp_ready);
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado));
}

t_pcb* desencolar_de_susp_ready(){
    pthread_mutex_lock(&mutex_susp_ready);
    t_pcb* pcb = NULL;
    if (!queue_is_empty(cola_susp_ready)) {
        pcb = (t_pcb*) queue_pop(cola_susp_ready);
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    return pcb;
}

void destruir_colas() {
    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);
    pthread_mutex_destroy(&mutex_susp_ready);
    pthread_mutex_destroy(&mutex_susp_block);
    pthread_mutex_destroy(&mutex_block_sleep);
    pthread_mutex_destroy(&mutex_block_stdin);
    pthread_mutex_destroy(&mutex_block_stdout);
    
    sem_destroy(&sem_procesos_new);
    sem_destroy(&sem_procesos_ready);

    queue_destroy_and_destroy_elements(cola_new, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_susp_ready, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_susp_block, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_block_sleep, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_block_stdin, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_block_stdout, (void*)destruir_pcb);

    if (colas_ready_multinivel != NULL) {
        for(int i = 0; i < cantidad_niveles_prioridad; i++) {
            queue_destroy_and_destroy_elements(colas_ready_multinivel[i], (void*)destruir_pcb);
        }
        free(colas_ready_multinivel);
    }

}

void encolar_en_block_sleep(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_block_sleep);
    queue_push(cola_block_sleep, pcb);
    pthread_mutex_unlock(&mutex_block_sleep);
}

void encolar_en_block_stdin(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_block_stdin);
    queue_push(cola_block_stdin, pcb);
    pthread_mutex_unlock(&mutex_block_stdin);
}

void encolar_en_block_stdout(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_block_stdout);
    queue_push(cola_block_stdout, pcb);
    pthread_mutex_unlock(&mutex_block_stdout);
}

static t_pcb* buscar_y_remover_por_pid(t_queue* cola, pthread_mutex_t* mutex, uint32_t pid) {
    t_pcb* pcb_encontrado = NULL;

    pthread_mutex_lock(mutex);
    
    t_list* lista = cola->elements;
    int tamanio = list_size(lista);
    
    for (int i = 0; i < tamanio; i++) {
        t_pcb* pcb = (t_pcb*) list_get(lista, i);   
        if (pcb->pid == pid) {
            pcb_encontrado = (t_pcb*) list_remove(lista, i);
            break;
        }
    }
    pthread_mutex_unlock(mutex);
    return pcb_encontrado;
}


static t_pcb* buscar_y_remover_por_pid_y_bloqueo(t_queue* cola, pthread_mutex_t* mutex, uint32_t pid, uint32_t id_bloqueo) {
    t_pcb* pcb_encontrado = NULL;

    pthread_mutex_lock(mutex);
    
    t_list* lista = cola->elements;
    int tamanio = list_size(lista);
    
    for (int i = 0; i < tamanio; i++) {
        t_pcb* pcb = (t_pcb*) list_get(lista, i);   
        if (pcb->pid == pid && pcb->id_bloqueo == id_bloqueo) {
            pcb_encontrado = (t_pcb*) list_remove(lista, i);
            break;
        }
    }
    pthread_mutex_unlock(mutex);
    return pcb_encontrado;
}

t_pcb* desencolar_de_block_por_pid(uint32_t pid) {
    t_pcb* pcb_recuperado = NULL;

    pcb_recuperado = buscar_y_remover_por_pid(cola_block_sleep, &mutex_block_sleep, pid);
    if (pcb_recuperado != NULL) return pcb_recuperado; 

    pcb_recuperado = buscar_y_remover_por_pid(cola_block_stdin, &mutex_block_stdin, pid);
    if (pcb_recuperado != NULL) return pcb_recuperado;

    pcb_recuperado = buscar_y_remover_por_pid(cola_block_stdout, &mutex_block_stdout, pid);
    
    return pcb_recuperado; 
}

t_pcb* desencolar_de_block_por_pid_y_bloqueo(uint32_t pid, uint32_t id_bloqueo) {
    t_pcb* pcb_recuperado = NULL;

    pcb_recuperado = buscar_y_remover_por_pid_y_bloqueo(cola_block_sleep, &mutex_block_sleep, pid, id_bloqueo);
    if (pcb_recuperado != NULL) return pcb_recuperado; 

    pcb_recuperado = buscar_y_remover_por_pid_y_bloqueo(cola_block_stdin, &mutex_block_stdin, pid, id_bloqueo);
    if (pcb_recuperado != NULL) return pcb_recuperado;

    pcb_recuperado = buscar_y_remover_por_pid_y_bloqueo(cola_block_stdout, &mutex_block_stdout, pid, id_bloqueo);
    
    return pcb_recuperado; 
}

t_pcb* desencolar_de_susp_block_por_pid(uint32_t pid) {
    return buscar_y_remover_por_pid(cola_susp_block, &mutex_susp_block, pid);
}

void reubicar_en_ready(t_pcb* pcb, uint32_t prioridad_vieja) {
    pthread_mutex_lock(&mutex_cola_ready);
    
    t_list* lista_vieja = colas_ready_multinivel[prioridad_vieja]->elements;
    bool estaba_en_ready = false;
    
    for (int i = 0; i < list_size(lista_vieja); i++) {
        t_pcb* p = (t_pcb*) list_get(lista_vieja, i);
        if (p->pid == pcb->pid) {
            list_remove(lista_vieja, i);
            estaba_en_ready = true;
            break;
        }
    }

    if (estaba_en_ready) {
        queue_push(colas_ready_multinivel[pcb->prioridad], pcb);
        log_info(logger_scheduler, "PID %d reubicado de la cola READY %d a la cola READY %d", 
                 pcb->pid, prioridad_vieja, pcb->prioridad);
    }
    
    pthread_mutex_unlock(&mutex_cola_ready);

    if (estaba_en_ready) {
        evaluar_desalojo(pcb);
    }
}