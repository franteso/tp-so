#include "colas_estados.h"
#include "scheduler_gestor.h" // <-- Traemos tu logger_scheduler global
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
    
    // Ya no hacemos log_create() aquí porque lo hace el main()
}

// --- WRAPPERS PARA NEW ---

void encolar_en_new(t_pcb* pcb) {
    t_estado estado_anterior = pcb->estado;
    pcb->estado = NEW; 

    pthread_mutex_lock(&mutex_cola_new);
    queue_push(cola_new, pcb);
    pthread_mutex_unlock(&mutex_cola_new);
    
    // Usamos TU logger global
    log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado %s", 
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado));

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
             pcb->pid, estado_a_string(estado_anterior), estado_a_string(pcb->estado));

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
    
    // Ya no hacemos log_destroy() aquí porque lo hace el main() al cerrar todo
}

void encolar_en_block_sleep(t_pcb* pcb) {
    pthread_mutex_lock(&mutex_block_sleep);
    queue_push(cola_block_sleep, pcb);
    pthread_mutex_unlock(&mutex_block_sleep);
    
    // (Nota para Dev B: Si el hilo de IO necesita un sem_post para despertar, 
    // lo puede agregar acá mismo en el futuro).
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