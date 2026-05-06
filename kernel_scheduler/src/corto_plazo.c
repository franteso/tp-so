#include "corto_plazo.h"
#include "colas_estados.h"
#include "utils.h"             // <--- ACÁ ESTÁN LAS FUNCIONES DE PAQUETES
#include "scheduler_gestor.h"   // <--- ACÁ ESTÁ EL LOGGER Y LAS VARIABLES GLOBALES
// NOTA: Acá tenés que incluir el archivo donde estén definidos 
// logger_scheduler y planification_algorithm globales (ej: "scheduler_gestor.h" o el nombre que le hayan puesto)
#include <commons/string.h>
#include <stdlib.h>

// --- ESTRUCTURAS DE MULTIPROCESAMIENTO ---
t_queue* cpus_libres;
sem_t sem_cpus_libres;
pthread_mutex_t mutex_cpus_libres;

t_dictionary* cpus_ocupadas;
pthread_mutex_t mutex_cpus_ocupadas;

// Estructura para pasarle los datos al hilo cronómetro
typedef struct {
    int socket_cpu;
    uint32_t pid_esperado;
} t_args_timer;

void* cronometro_quantum(void* arg) {
    t_args_timer* args = (t_args_timer*) arg;
    
    // Dormimos el hilo por el tiempo del quantum (usleep usa microsegundos, así que multiplicamos por 1000 si tu quantum está en milisegundos)
    // Asumimos que rr_quantum es una variable global leída de la config
    usleep(rr_quantum * 1000); 

    // Al despertar, verificamos si el proceso SIGUE en esa CPU. 
    // (Podría haber terminado o bloqueado por IO antes de que termine el quantum)
    char* key = string_itoa(args->socket_cpu);
    
    pthread_mutex_lock(&mutex_cpus_ocupadas);
    t_pcb* pcb_actual = (t_pcb*) dictionary_get(cpus_ocupadas, key);
    pthread_mutex_unlock(&mutex_cpus_ocupadas);
    
    free(key);

    // Si hay un proceso ahí y es el MISMO proceso que mandamos a ejecutar, lo interrumpimos
    if (pcb_actual != NULL && pcb_actual->pid == args->pid_esperado) {
        log_info(logger_scheduler, "Fin de quantum para PID: %d. Enviando interrupción...", args->pid_esperado);
        
        t_paquete* paquete_interrupcion = crear_paquete();
        paquete_interrupcion->codigo_operacion = INTERRUPCION_QUANTUM; // Usando el de tu utils.h
        
        enviar_paquete(paquete_interrupcion, args->socket_cpu);
        eliminar_paquete(paquete_interrupcion);
    }

    free(args);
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
    
    // Avisamos que hay una CPU nueva disponible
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

// --- PLANIFICADOR DE CORTO PLAZO (DISPATCHER) ---

void* hilo_planificador_corto_plazo(void* arg) {
    // log_info(logger_scheduler, "Planificador de Corto Plazo iniciado.");

    while(1) {
        // 1. ESPERAMOS QUE HAYA PROCESOS Y CPUS DISPONIBLES
        sem_wait(&sem_procesos_ready); // Lo maneja Martín desde encolar_en_ready
        sem_wait(&sem_cpus_libres);    // Lo manejamos nosotros acá

        // 2. OBTENEMOS LA CPU LIBRE
        pthread_mutex_lock(&mutex_cpus_libres);
        int* socket_ptr = (int*) queue_pop(cpus_libres);
        pthread_mutex_unlock(&mutex_cpus_libres);
        
        int socket_cpu = *socket_ptr;
        free(socket_ptr);

        // 3. OBTENEMOS EL PROCESO DE READY
        // TODO: Acá en el futuro agregaremos la lógica de prioridades/Colas Multinivel
        // Por ahora, FIFO y RR sacan el primero de la cola READY directamente.
        t_pcb* pcb_a_ejecutar = desencolar_de_ready();

        // 4. CAMBIO DE ESTADO
        t_estado estado_anterior = pcb_a_ejecutar->estado;
        pcb_a_ejecutar->estado = EXEC;
        
        // Log Obligatorio
        // log_info(logger_scheduler, "## (%d) Pasa del estado %s al estado EXEC", pcb_a_ejecutar->pid, estado_a_string(estado_anterior));

        // 5. REGISTRAMOS LA CPU COMO OCUPADA
        char* key = string_itoa(socket_cpu);
        pthread_mutex_lock(&mutex_cpus_ocupadas);
        dictionary_put(cpus_ocupadas, key, pcb_a_ejecutar);
        pthread_mutex_unlock(&mutex_cpus_ocupadas);
        free(key);

        t_paquete* paquete_dispatch = crear_paquete();
        paquete_dispatch->codigo_operacion = DESPACHAR_PROCESO; 
        agregar_a_paquete(paquete_dispatch, &(pcb_a_ejecutar->pid), sizeof(uint32_t));
        
        enviar_paquete(paquete_dispatch, socket_cpu);
        eliminar_paquete(paquete_dispatch);
        
        log_info(logger_scheduler, "PID: %d enviado a ejecutar en socket CPU: %d", pcb_a_ejecutar->pid, socket_cpu);

        // 7. INICIO DE QUANTUM (SOLO SI ES ROUND ROBIN)
        if (strcmp(planification_algorithm, "RR") == 0) {
            t_args_timer* args_timer = malloc(sizeof(t_args_timer));
            args_timer->socket_cpu = socket_cpu;
            args_timer->pid_esperado = pcb_a_ejecutar->pid;

            pthread_t hilo_timer;
            pthread_create(&hilo_timer, NULL, cronometro_quantum, args_timer);
            pthread_detach(hilo_timer); // Se desprende para no bloquear al dispatcher
        }
    }
    return NULL;
}