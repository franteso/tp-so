#include "com_stick_swap.h"
#include "segmentacion.h"

static void destruir_lista_bloques(void* elemento) {
    list_destroy_and_destroy_elements((t_list*)elemento, free);
}

void* pedir_segmento_stick(t_segmento* segmento) {
    return NULL;
}

void mandar_segmento_stick(t_segmento* segmento,void* datos) {
    
}



void mandar_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento) {

    if (segmento->base == -1 || segmento->limite == 0) {
        return; 
    }
    int cant_bloques = (segmento->limite + block_size - 1) / block_size;
    t_list* bloques_elegidos = list_create();

    pthread_mutex_lock(&mutex_swap);
    int encontrados = 0;
    for (int i = 0; i < total_bloques_swap && encontrados < cant_bloques; i++) {
        if (swap_bloques_libres[i]) {
            int* pos_block = malloc(sizeof(int));
            *pos_block = i;
            list_add(bloques_elegidos, pos_block);
            swap_bloques_libres[i] = false; 
            encontrados++;
        }
    }
    pthread_mutex_unlock(&mutex_swap);

    if (encontrados < cant_bloques) {
        log_error(logger_memory, "## PID: %d - Sin espacio libre en SWAP para sus segmentos", proc->pid);
        
        pthread_mutex_lock(&mutex_swap);
        for (int i = 0; i < list_size(bloques_elegidos); i++) {
            int block_id = *(int*)list_get(bloques_elegidos, i);
            swap_bloques_libres[block_id] = true;
        }
        pthread_mutex_unlock(&mutex_swap);

        list_destroy_and_destroy_elements(bloques_elegidos, free);
        return;
    }
    char seg_id_str[10];
    sprintf(seg_id_str, "%d", segmento->id);
    dictionary_put(proc->segmentos_swap, seg_id_str, bloques_elegidos);

    void* segmento_data = pedir_segmento_stick(segmento);
    
    pthread_mutex_lock(&mutex_swap); 
    for (int k = 0; k < list_size(bloques_elegidos); k++) {
        int block_id = *(int*)list_get(bloques_elegidos, k);

        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = ESCRIBIR_BLOQUE;
        agregar_a_paquete(paquete, &block_id, sizeof(int));
        agregar_a_paquete(paquete, segmento_data, block_size);
        enviar_paquete(paquete, socket_swap);
        eliminar_paquete(paquete);

        
        int op = recibir_operacion(socket_swap);
        t_list* resp = recibir_paquete(socket_swap);
        list_destroy_and_destroy_elements(resp, free);
    }
    pthread_mutex_unlock(&mutex_swap);
    
    free(segmento_data);
    liberar_hueco(segmento->base, segmento->limite);
    segmento->base = -1;
    
    log_info(logger_memory, "## PID: %d - Segmento %d movido a SWAP. Memoria principal liberada.", proc->pid, segmento->id);
}

void pedir_segmento_swap(t_proceso_memoria* proc, t_segmento* segmento) {

    char seg_id_str[10];
    sprintf(seg_id_str, "%d", segmento->id);
    t_list* bloques = dictionary_get(proc->segmentos_swap, seg_id_str);
    if (bloques == NULL) {
        return; 
    }

    pthread_mutex_lock(&mutex_swap); 
    for (int k = 0; k < list_size(bloques); k++) {
        int block_id = *(int*)list_get(bloques, k);

        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = LEER_BLOQUE;
        agregar_a_paquete(paquete, &block_id, sizeof(int));
        enviar_paquete(paquete, socket_swap);
        eliminar_paquete(paquete);

        
        int op = recibir_operacion(socket_swap);
        t_list* resp = recibir_paquete(socket_swap);
        void* datos = list_get(resp, 0); 
        mandar_segmento_stick(segmento,datos);
        log_info(logger_memory, "## PID: %d - Bloque %d recuperado de SWAP para segmento %d", 
                 proc->pid, block_id, segmento->id);

        list_destroy_and_destroy_elements(resp, free);
    }
    pthread_mutex_unlock(&mutex_swap);


    pthread_mutex_lock(&mutex_swap);
    for (int k = 0; k < list_size(bloques); k++) {
        int block_id = *(int*)list_get(bloques, k);
        swap_bloques_libres[block_id] = true;
    }
    pthread_mutex_unlock(&mutex_swap);

    
    dictionary_remove_and_destroy_element(proc->segmentos_swap, seg_id_str, destruir_lista_bloques);
}

void iniciar_conexion_swap(t_list* contenido, int socket) {
    socket_swap = socket;
    block_size  = *(int*) list_get(contenido, 0);
    file_size   = *(int*) list_get(contenido, 1);
    log_info(logger_memory, "## SWAP Conectado - FD: %d - Block Size: %d - File Size: %d", socket, block_size, file_size);
    
    pthread_mutex_lock(&mutex_swap);

    total_bloques_swap = file_size / block_size;
    swap_bloques_libres = (bool*) malloc(sizeof(bool) * total_bloques_swap);
    for (int i = 0; i < total_bloques_swap; i++) {
        swap_bloques_libres[i] = true;
    }
    
    pthread_mutex_unlock(&mutex_swap);

    list_destroy_and_destroy_elements(contenido, free);
}