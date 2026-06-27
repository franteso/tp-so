#include "com_stick_swap.h"
#include "segmentacion.h"
#include "iniciar_conexiones_kernel_memory.h"

static void manejar_desconexion_stick(int socket_stick) {
    pthread_mutex_lock(&mutex_sticks);
    for (int i = 0; i < list_size(sticks_conectados); i++) {
        t_mem_stick* stick = (t_mem_stick*) list_get(sticks_conectados, i);
        if (stick->socket == socket_stick) {
            list_remove(sticks_conectados, i);
            pthread_mutex_unlock(&mutex_sticks);

            log_warning(logger_memory, "Memory Stick desconectado (FD: %d) - memoria corrupta", socket_stick);
            t_paquete* paquete = crear_paquete();
            paquete->codigo_operacion = DESCONEXION_MSTICK;
            enviar_paquete_eventos_scheduler(paquete);
            eliminar_paquete(paquete);

            close(socket_stick);
            pthread_mutex_destroy(&stick->mutex_socket);
            free(stick);
            return;
        }
    }
    pthread_mutex_unlock(&mutex_sticks);
}

static void destruir_lista_bloques(void *elemento)
{
    list_destroy_and_destroy_elements((t_list *)elemento, free);
}
void mandar_segmento_swap(t_proceso_memoria *proc, t_segmento *segmento, t_list *bloques_elegidos)
{

    if (segmento->base == -1 || segmento->limite == 0)
    {
        if (bloques_elegidos != NULL)
            list_destroy_and_destroy_elements(bloques_elegidos, free);
        return;
    }
    char seg_id_str[10];
    sprintf(seg_id_str, "%d", segmento->id);
    dictionary_put(proc->segmentos_swap, seg_id_str, bloques_elegidos);

    void *segmento_data = pedir_segmento_stick(segmento);

    pthread_mutex_lock(&mutex_swap);
    for (int k = 0; k < list_size(bloques_elegidos); k++)
    {
        int block_id = *(int *)list_get(bloques_elegidos, k);

        t_paquete *paquete = crear_paquete();
        paquete->codigo_operacion = ESCRIBIR_BLOQUE;
        agregar_a_paquete(paquete, &block_id, sizeof(int));
        
        int offset_en_segmento = k * block_size;
        int bytes_restantes = segmento->limite - offset_en_segmento;
        int a_copiar = (bytes_restantes > block_size) ? block_size : (bytes_restantes > 0 ? bytes_restantes : 0);
        
        void* buffer = malloc(block_size);
        memset(buffer, 0, block_size);
        if (a_copiar > 0 && segmento_data != NULL) memcpy(buffer, (char*)segmento_data + offset_en_segmento, a_copiar);
        
        agregar_a_paquete(paquete, buffer, block_size);
        enviar_paquete(paquete, socket_swap);
        eliminar_paquete(paquete);
        free(buffer);

        recibir_operacion(socket_swap);
        t_list *resp = recibir_paquete(socket_swap);
        list_destroy_and_destroy_elements(resp, free);
    }
    pthread_mutex_unlock(&mutex_swap);

    if (segmento_data != NULL) free(segmento_data);
    liberar_hueco(segmento->base, segmento->limite);
    segmento->base = -1;

    log_info(logger_memory, "## PID: %d - Segmento %d movido a SWAP. Memoria principal liberada.", proc->pid, segmento->id);
}

void pedir_segmento_swap(t_proceso_memoria *proc, t_segmento *segmento)
{

    char seg_id_str[10];
    sprintf(seg_id_str, "%d", segmento->id);
    t_list *bloques = dictionary_get(proc->segmentos_swap, seg_id_str);
    if (bloques == NULL)
    {
        return;
    }

    pthread_mutex_lock(&mutex_swap);
    for (int k = 0; k < list_size(bloques); k++)
    {
        int block_id = *(int *)list_get(bloques, k);

        t_paquete *paquete = crear_paquete();
        paquete->codigo_operacion = LEER_BLOQUE;
        agregar_a_paquete(paquete, &block_id, sizeof(int));
        enviar_paquete(paquete, socket_swap);
        eliminar_paquete(paquete);

        recibir_operacion(socket_swap);
        t_list *resp = recibir_paquete(socket_swap);
        void *datos = list_get(resp, 0);
        mandar_segmento_stick(segmento, datos);
        log_info(logger_memory, "## PID: %d - Bloque %d recuperado de SWAP para segmento %d",
                 proc->pid, block_id, segmento->id);

        list_destroy_and_destroy_elements(resp, free);
    }
    pthread_mutex_unlock(&mutex_swap);

    pthread_mutex_lock(&mutex_swap);
    for (int k = 0; k < list_size(bloques); k++)
    {
        int block_id = *(int *)list_get(bloques, k);
        swap_bloques_libres[block_id] = true;
    }
    pthread_mutex_unlock(&mutex_swap);

    void *removed = dictionary_remove(proc->segmentos_swap, seg_id_str);
    if (removed != NULL)
        destruir_lista_bloques(removed);
}

void iniciar_conexion_swap(t_list *contenido, int socket)
{
    socket_swap = socket;
    block_size = *(int *)list_get(contenido, 0);
    file_size = *(int *)list_get(contenido, 1);
    log_info(logger_memory, "## SWAP Conectado - FD: %d - Block Size: %d - File Size: %d", socket, block_size, file_size);

    pthread_mutex_lock(&mutex_swap);

    total_bloques_swap = file_size / block_size;
    swap_bloques_libres = (bool *)malloc(sizeof(bool) * total_bloques_swap);
    for (int i = 0; i < total_bloques_swap; i++)
    {
        swap_bloques_libres[i] = true;
    }

    pthread_mutex_unlock(&mutex_swap);

    list_destroy_and_destroy_elements(contenido, free);
}

char *leer_bytes_mstick(t_dir_fisica *dir, int tamanio)
{
    int tamanio_restante = tamanio;
    int dir_actual = dir->base + dir->offset;
    int bytes_procesados = 0;
    char *buffer_final = malloc(tamanio);

    while (tamanio_restante > 0)
    {
        bool found = false;
        int socket = -1;
        int offset_stick = 0;
        int a_leer = 0;
        t_mem_stick *stick_encontrado = NULL;

        pthread_mutex_lock(&mutex_sticks);
        for (int i = 0; i < list_size(sticks_conectados); i++)
        {
            t_mem_stick *stick_act = list_get(sticks_conectados, i);
            if (dir_actual >= stick_act->base && dir_actual < (stick_act->base + stick_act->tamanio))
            {
                offset_stick = dir_actual - stick_act->base;
                int espacio_disponible_en_stick = stick_act->tamanio - offset_stick;
                a_leer = (espacio_disponible_en_stick >= tamanio_restante) ? tamanio_restante : espacio_disponible_en_stick;
                socket = stick_act->socket;
                stick_encontrado = stick_act;
                found = true;
                break;
            }
        }
        pthread_mutex_unlock(&mutex_sticks);

        if (!found) {
            log_error(logger_memory, "Dirección física %d fuera de rango de sticks (Loop infinito evitado)", dir_actual);
            free(buffer_final);
            return NULL;
        }

        pthread_mutex_lock(&stick_encontrado->mutex_socket);

        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = LEER_MEMORIA;
        agregar_a_paquete(paquete, &offset_stick, sizeof(int));
        agregar_a_paquete(paquete, &a_leer, sizeof(int));
        enviar_paquete(paquete, socket);
        eliminar_paquete(paquete);

        int op = recibir_operacion(socket);
        if (op == RESPUESTA_OK)
        {
            t_list* resp = recibir_paquete(socket);
            void* datos_recibidos = list_get(resp, 0);
            memcpy(buffer_final + bytes_procesados, datos_recibidos, a_leer);
            list_destroy_and_destroy_elements(resp, free);
            log_info(logger_memory, "Memoria leída - MStick FD: %d - Offset local: %d - Tamaño: %d", socket, offset_stick, a_leer);
        }
        else
        {
            log_error(logger_memory, "Fallo al leer del Memory Stick FD: %d", socket);
            pthread_mutex_unlock(&stick_encontrado->mutex_socket);
            if (op == -1) {
                manejar_desconexion_stick(socket);
            }
            free(buffer_final);
            return NULL;
        }

        pthread_mutex_unlock(&stick_encontrado->mutex_socket);

        tamanio_restante -= a_leer;
        dir_actual += a_leer;
        bytes_procesados += a_leer;
    }
    return buffer_final;
}

int escribir_bytes_mstick(t_dir_fisica *dir, int tamanio, char *bytes_escribir)
{
    int tamanio_restante = tamanio;
    int dir_actual = dir->base + dir->offset;
    int bytes_procesados = 0;

    while (tamanio_restante > 0)
    {
        bool found = false;
        int socket = -1;
        int offset_stick = 0;
        int a_escribir = 0;
        t_mem_stick *stick_encontrado = NULL;

        pthread_mutex_lock(&mutex_sticks);
        for (int i = 0; i < list_size(sticks_conectados); i++)
        {
            t_mem_stick *stick_act = list_get(sticks_conectados, i);
            if (dir_actual >= stick_act->base && dir_actual < (stick_act->base + stick_act->tamanio))
            {
                offset_stick = dir_actual - stick_act->base;
                int espacio_disponible_en_stick = stick_act->tamanio - offset_stick;
                a_escribir = (espacio_disponible_en_stick >= tamanio_restante) ? tamanio_restante : espacio_disponible_en_stick;
                socket = stick_act->socket;
                stick_encontrado = stick_act;
                found = true;
                break;
            }
        }
        pthread_mutex_unlock(&mutex_sticks);

        if (!found) {
            log_error(logger_memory, "Dirección física %d fuera de rango de sticks (Loop infinito evitado)", dir_actual);
            return -1;
        }

        pthread_mutex_lock(&stick_encontrado->mutex_socket);

        t_paquete* paquete = crear_paquete();
        paquete->codigo_operacion = ESCRIBIR_MEMORIA;
        agregar_a_paquete(paquete, &offset_stick, sizeof(int));
        agregar_a_paquete(paquete, &a_escribir, sizeof(int));
        agregar_a_paquete(paquete, bytes_escribir + bytes_procesados, a_escribir);
        enviar_paquete(paquete, socket);
        eliminar_paquete(paquete);

        int op = recibir_operacion(socket);
        if (op == RESPUESTA_OK)
        {
            t_list* resp = recibir_paquete(socket);
            list_destroy_and_destroy_elements(resp, free);
            log_info(logger_memory, "Memoria escrita - MStick FD: %d - Offset local: %d - Tamaño: %d", socket, offset_stick, a_escribir);
        }
        else
        {
            log_error(logger_memory, "Fallo al escribir en el Memory Stick FD: %d", socket);
            pthread_mutex_unlock(&stick_encontrado->mutex_socket);
            if (op == -1) {
                manejar_desconexion_stick(socket);
            }
            return -1;
        }

        pthread_mutex_unlock(&stick_encontrado->mutex_socket);

        tamanio_restante -= a_escribir;
        dir_actual += a_escribir;
        bytes_procesados += a_escribir;
    }
    return 1;
}

void *pedir_segmento_stick(t_segmento *segmento)
{
    t_dir_fisica dir;
    dir.base = segmento->base;
    dir.offset = 0;

    log_info(logger_memory, "Pidiendo segmento %d completo a MSticks - Base: %d - Tamaño (Límite): %d", segmento->id, dir.base, segmento->limite);
    char *datos = leer_bytes_mstick(&dir, segmento->limite);
    if (datos == NULL) return NULL;
    return (void *)datos;
}

void mandar_segmento_stick(t_segmento *segmento, void *data)
{
    t_dir_fisica dir;
    dir.base = segmento->base;
    dir.offset = 0;

    log_info(logger_memory, "Mandando segmento %d completo a MSticks - Base: %d - Tamaño (Límite): %d", segmento->id, dir.base, segmento->limite);
    escribir_bytes_mstick(&dir, segmento->limite, (char *)data);
}