#include "colas_estados.h"
#include "scheduler_gestor.h"
#include "manejo_pcb.h"
#include <stdlib.h>

t_queue* cola_new;
t_queue* cola_ready;

t_queue* cola_block_sleep;
t_queue* cola_block_stdin;
t_queue* cola_block_stdout;

pthread_mutex_t mutex_cola_new;
pthread_mutex_t mutex_cola_ready;

pthread_mutex_t mutex_block_sleep;
pthread_mutex_t mutex_block_stdin;
pthread_mutex_t mutex_block_stdout;

sem_t sem_procesos_new;
sem_t sem_procesos_ready;

// --- FUNCIONES AUXILIARES ---

const char* estado_a_string(t_estado estado) {
    switch (estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case EXEC: return "EXEC";
        case BLOCK: return "BLOCK";
        case EXIT: return "EXIT";
        default: return "UNKNOWN";
    }
}

// --- INICIALIZACIÓN ---

void inicializar_colas() {
    cola_new = queue_create();
    cola_ready = queue_create();

    cola_block_sleep = queue_create();
    cola_block_stdin = queue_create();
    cola_block_stdout = queue_create();

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);

    pthread_mutex_init(&mutex_block_sleep, NULL);
    pthread_mutex_init(&mutex_block_stdin, NULL);
    pthread_mutex_init(&mutex_block_stdout, NULL);

    sem_init(&sem_procesos_new, 0, 0);
    sem_init(&sem_procesos_ready, 0, 0);
}

// --- WRAPPERS PARA NEW ---

void encolar_en_new(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = NEW; 

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);
    
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado)); // LOG obligatorio

    sem_post(&sem_procesos_new);
}

t_pcb* desencolar_de_new() {
    pthread_mutex_lock(&mutex_cola_new);
    t_pcb* pcb = (t_pcb*) queue_pop(cola_new);
    pthread_mutex_unlock(&mutex_cola_new);
    
    return pcb;
}

// --- WRAPPERS PARA READY ---

void encolar_en_ready(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = READY; 

    pthread_mutex_lock(&mutex_cola_ready);
    queue_push(cola_ready, pcb);
    pthread_mutex_unlock(&mutex_cola_ready);
    
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado)); // LOG obligatorio

    sem_post(&sem_procesos_ready);
}

t_pcb* desencolar_de_ready() {
    pthread_mutex_lock(&mutex_cola_ready);
    t_pcb* pcb = (t_pcb*) queue_pop(cola_ready);
    pthread_mutex_unlock(&mutex_cola_ready);
    
    return pcb;
}

// --- DESTRUCCIÓN ---
void destruir_colas() {
    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);

    pthread_mutex_destroy(&mutex_block_sleep);
    pthread_mutex_destroy(&mutex_block_stdin);
    pthread_mutex_destroy(&mutex_block_stdout);
    
    sem_destroy(&sem_procesos_new);
    sem_destroy(&sem_procesos_ready);

    queue_destroy_and_destroy_elements(cola_new, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_ready, (void*)destruir_pcb);

    queue_destroy_and_destroy_elements(cola_block_sleep, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_block_stdin, (void*)destruir_pcb);
    queue_destroy_and_destroy_elements(cola_block_stdout, (void*)destruir_pcb);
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
    
    // Accedemos a la lista interna que tiene la cola de las commons
    t_list* lista = cola->elements;
    int tamanio = list_size(lista);
    
    for (int i = 0; i < tamanio; i++) {
        t_pcb* pcb = (t_pcb*) list_get(lista, i);
        
        if (pcb->pid == pid) {
            // Una vez encontrado, se remueve de la lista original
            pcb_encontrado = (t_pcb*) list_remove(lista, i);
            break;
        }
    }
    
    pthread_mutex_unlock(mutex);
    
    return pcb_encontrado;
}

// Busca el PCB en todas las colas de BLOCK y lo extrae
t_pcb* desencolar_de_block_por_pid(uint32_t pid) {
    t_pcb* pcb_recuperado = NULL;

    // 1. Buscamos en la cola SLEEP
    pcb_recuperado = buscar_y_remover_por_pid(cola_block_sleep, &mutex_block_sleep, pid);
    if (pcb_recuperado != NULL) return pcb_recuperado; 

    // 2. Si no estaba, buscamos en la cola STDIN
    pcb_recuperado = buscar_y_remover_por_pid(cola_block_stdin, &mutex_block_stdin, pid);
    if (pcb_recuperado != NULL) return pcb_recuperado;

    // 3. Si tampoco estaba, buscamos en la cola STDOUT
    pcb_recuperado = buscar_y_remover_por_pid(cola_block_stdout, &mutex_block_stdout, pid);
    
    return pcb_recuperado; 
}