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

        // 6. ENVIAMOS EL CONTEXTO A LA CPU
        // TODO: Crear paquete de DISPATCH, serializar el t_pcb y hacer enviar_paquete(paquete, socket_cpu);
        // 6. ENVIAMOS EL PID A LA CPU (DISPATCH)
        t_paquete* paquete_dispatch = crear_paquete();
        
        // Asegurate de que DISPATCH_PROCESO exista en tu enum de op_code (en utils.h o donde lo tengan)
        paquete_dispatch->codigo_operacion = DESPACHAR_PROCESO; 
        
        agregar_a_paquete(paquete_dispatch, &(pcb_a_ejecutar->pid), sizeof(uint32_t));
        
        // Enviamos al socket de la CPU que acabamos de sacar de la cola de libres
        enviar_paquete(paquete_dispatch, socket_cpu);
        eliminar_paquete(paquete_dispatch);
        
        log_info(logger_scheduler, "PID: %d enviado a ejecutar en socket CPU: %d", pcb_a_ejecutar->pid, socket_cpu);
    }
    return NULL;
}