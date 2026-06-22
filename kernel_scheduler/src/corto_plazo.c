#include "corto_plazo.h"
#include "colas_estados.h"
#include "utils.h"
#include "scheduler_gestor.h"
#include <commons/string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>

bool compactacion_activa = false;
pthread_mutex_t mutex_compactacion = PTHREAD_MUTEX_INITIALIZER;

t_queue* cpus_libres;
sem_t sem_cpus_libres;
pthread_mutex_t mutex_cpus_libres;

t_dictionary* cpus_ocupadas;
pthread_mutex_t mutex_cpus_ocupadas;

typedef struct {
    int socket_cpu;
    uint32_t pid_esperado;
    uint32_t id_rafaga_esperado;
} t_args_timer;

static int peor_prioridad_global;
static t_pcb* pcb_a_desalojar_global;
static char* cpu_key_global;

void activar_pausa_compactacion() {
    pthread_mutex_lock(&mutex_compactacion);
    compactacion_activa = true;
    pthread_mutex_unlock(&mutex_compactacion);
}

void desactivar_pausa_compactacion() {
    pthread_mutex_lock(&mutex_compactacion);
    compactacion_activa = false;
    pthread_mutex_unlock(&mutex_compactacion);
}

void buscar_peor_prioridad(char* key, void* value) {
    t_pcb* pcb_exec = (t_pcb*) value;
    
    // Si la prioridad es un número mayor (es decir, una peor prioridad)
    if (pcb_exec->prioridad > peor_prioridad_global) {
        peor_prioridad_global = pcb_exec->prioridad;
        pcb_a_desalojar_global = pcb_exec;
        cpu_key_global = key; // Guardamos el socket de la CPU afectada
    }
}

void* cronometro_quantum(void* arg) {
    t_args_timer* args = (t_args_timer*) arg;
    int socket_cpu = args->socket_cpu;
    uint32_t pid_esperado = args->pid_esperado;
    uint32_t id_rafaga_esperado = args->id_rafaga_esperado; // Recuperamos la foto
    free(args);

    usleep(rr_quantum * 1000); // Dormir por el tiempo de RR_QUANTUM

    char* key = string_itoa(socket_cpu);
    
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    t_pcb* pcb_actual = (t_pcb*) dictionary_get(cpus_ocupadas, key);
    
    // VALIDACIÓN ESTRICTA: ¿Mismo proceso Y mismo ticket?
    if (pcb_actual != NULL && pcb_actual->pid == pid_esperado && pcb_actual->id_rafaga == id_rafaga_esperado) {
        
        t_paquete* interrupcion = crear_paquete();
        interrupcion->codigo_operacion = INTERRUPCION_QUANTUM;
        
        // --- NUEVO: LE ADJUNTAMOS EL PID AL PAQUETE ---
        agregar_a_paquete(interrupcion, &pid_esperado, sizeof(uint32_t));
        
        enviar_paquete(interrupcion, socket_cpu);
        eliminar_paquete(interrupcion);
        
        log_info(logger_scheduler, "Reloj: Interrupción de Fin de Quantum enviada a CPU en socket %d para PID %d", socket_cpu, pid_esperado);
    }
    
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
    free(key);
    
    return NULL;
}

void inicializar_corto_plazo() {
    cpus_libres = queue_create();
    sem_init(&sem_cpus_libres, 0, 0);
    pthread_mutex_init(&mutex_cpus_libres, NULL);

    cpus_ocupadas = dictionary_create();
    pthread_mutex_init(&mutex_cpus_ocupadas, NULL);
}

void registrar_cpu_libre(int socket_cpu) {
    int* socket_ptr = malloc(sizeof(int));
    *socket_ptr = socket_cpu;
    
    pthread_mutex_lock(&mutex_cpus_libres);
    queue_push(cpus_libres, socket_ptr);
    pthread_mutex_unlock(&mutex_cpus_libres);
    sem_post(&sem_cpus_libres); 
}

t_pcb* obtener_pcb_por_socket(int socket_cpu) {
    char* key = string_itoa(socket_cpu);
    
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    // Removemos el PCB del diccionario porque va a dejar de ejecutar
    t_pcb* pcb = (t_pcb*) dictionary_remove(cpus_ocupadas, key); 
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
    
    free(key);
    return pcb;
}

void evaluar_desalojo(t_pcb* pcb_nuevo) {
    // 1. Validamos que estemos en CMN y el desalojo esté habilitado
    if (strcmp(planification_algorithm, "CMN") != 0 || strcmp(queue_preemption, "TRUE") != 0) {
        return; 
    }

    pthread_mutex_lock(&mutex_cpus_ocupadas);
    
    // 2. Seteamos las variables del contexto estático ANTES de iterar
    // Asumimos que la peor prioridad de base es la del proceso nuevo
    peor_prioridad_global = pcb_nuevo->prioridad;
    pcb_a_desalojar_global = NULL;
    cpu_key_global = NULL;

    // 3. Iteramos de forma segura pasando nuestra función estándar
    dictionary_iterator(cpus_ocupadas, buscar_peor_prioridad);

    // 4. Si el iterador encontró a un proceso peor, le mandamos la interrupción
    if (pcb_a_desalojar_global != NULL && cpu_key_global != NULL) {
        int socket_cpu = atoi(cpu_key_global);
        
        // Log mínimo y obligatorio
        log_info(logger_scheduler, "## (%d) Prioridad: %d Desalojado por cola más prioritaria por el proceso %d con prioridad %d", 
                 pcb_a_desalojar_global->pid, pcb_a_desalojar_global->prioridad, 
                 pcb_nuevo->pid, pcb_nuevo->prioridad);

        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = INTERRUPCION_DESALOJO;
        // se le adjunta el PID al paquete
        agregar_a_paquete(paquete, &(pcb_a_desalojar_global->pid), sizeof(uint32_t));

        enviar_paquete(paquete, socket_cpu);
        eliminar_paquete(paquete);
    }
    
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
}

void* hilo_planificador_corto_plazo(void* arg) {
    log_info(logger_scheduler, "Planificador de Corto Plazo iniciado.");

    while(1) {
        // espera que haya procesos y cpus disponbles
        sem_wait(&sem_procesos_ready);
        sem_wait(&sem_cpus_libres);   
        
        pthread_mutex_lock(&mutex_compactacion);
        if (compactacion_activa) {
            pthread_mutex_unlock(&mutex_compactacion);

            sem_post(&sem_cpus_libres);
            sem_post(&sem_procesos_ready);
            usleep(50000); 
            continue;
        }
        pthread_mutex_unlock(&mutex_compactacion);
        pthread_mutex_lock(&mutex_cpus_libres);
        int* socket_ptr = (int*) queue_pop(cpus_libres);
        pthread_mutex_unlock(&mutex_cpus_libres);
        
        int socket_cpu = *socket_ptr;
        free(socket_ptr);

        t_pcb* pcb_a_ejecutar = desencolar_de_ready();

        t_estado estado_anterior = pcb_a_ejecutar->estado;
        pcb_a_ejecutar->estado = EXEC;
        
        log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXEC", pcb_a_ejecutar->pid, estado_a_string(estado_anterior));

        char* key = string_itoa(socket_cpu);
        pthread_mutex_lock(&mutex_cpus_ocupadas);
        dictionary_put(cpus_ocupadas, key, pcb_a_ejecutar);
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        free(key);

        t_paquete* paquete_dispatch = crear_paquete();
        paquete_dispatch->codigo_operacion = DESPACHAR_PROCESO; 
        agregar_a_paquete(paquete_dispatch, &(pcb_a_ejecutar->pid), sizeof(uint32_t));
        
        agregar_a_paquete(paquete_dispatch, &(pcb_a_ejecutar->registros), sizeof(t_registro));
        enviar_paquete(paquete_dispatch, socket_cpu);
        eliminar_paquete(paquete_dispatch);
        
        log_info(logger_scheduler, "PID: %d enviado a ejecutar en socket CPU: %d", pcb_a_ejecutar->pid, socket_cpu);

        bool corresponde_rr = false;

        // Si el algoritmo es RR, a todos les toca cronómetro
        if (strcmp(planification_algorithm, "RR") == 0) {
            corresponde_rr = true;
        } 
        // Si es CMN, se verifica el algoritmo específico de la cola de este proceso
        else if (strcmp(planification_algorithm, "CMN") == 0) {
            // pcb_a_ejecutar->prioridad nos dice de qué cola salió.
            if (strcmp(queues_algorithms[pcb_a_ejecutar->prioridad], "RR") == 0) {
                corresponde_rr = true;
            }
        }

        // Si determinamos que le toca RR, prendemos el cronómetro
        if (corresponde_rr) {
            pcb_a_ejecutar->id_rafaga++; 

            t_args_timer* args_timer = malloc(sizeof(t_args_timer));
            args_timer->socket_cpu = socket_cpu;
            args_timer->pid_esperado = pcb_a_ejecutar->pid;
            args_timer->id_rafaga_esperado = pcb_a_ejecutar->id_rafaga;
            
            pthread_t hilo_timer;
            pthread_create(&hilo_timer, NULL, cronometro_quantum, args_timer);
            pthread_detach(hilo_timer);
        }
    }
    return NULL;
}