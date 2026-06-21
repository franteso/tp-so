#include "segmentacion.h"
#include "com_stick_swap.h"

static void destruir_bloques_swap_seg(void *elemento)
{
    t_list *lista = (t_list *)elemento;
    pthread_mutex_lock(&mutex_swap);
    for (int i = 0; i < list_size(lista); i++)
    {
        int block_id = *(int *)list_get(lista, i);
        swap_bloques_libres[block_id] = true;
    }
    pthread_mutex_unlock(&mutex_swap);
    list_destroy_and_destroy_elements(lista, free);
}

bool comparar_huecos_por_base_minimo(void *a, void *b)
{
    t_hueco *hueco_a = (t_hueco *)a;
    t_hueco *hueco_b = (t_hueco *)b;
    return hueco_a->base <= hueco_b->base;
}

void liberar_hueco(int base, int tamanio)
{
    t_hueco *nuevo = malloc(sizeof(t_hueco));
    nuevo->base = base;
    nuevo->tamanio = tamanio;

    pthread_mutex_lock(&mutex_segment);
    list_add_sorted(huecos_libres, nuevo, comparar_huecos_por_base_minimo);
    consolidar_huecos(huecos_libres);
    pthread_mutex_unlock(&mutex_segment);
}

void consolidar_huecos(t_list *lista)
{
    for (int i = 0; i < list_size(lista) - 1;)
    {
        t_hueco *actual = list_get(lista, i);
        t_hueco *siguiente = list_get(lista, i + 1);
        if (actual->base + actual->tamanio == siguiente->base)
        {
            actual->tamanio += siguiente->tamanio;
            list_remove_and_destroy_element(lista, i + 1, free);
        }
        else
        {
            i++;
        }
    }
}

int buscar_hueco(int tamanio_requerido, char *algoritmo)
{
    t_hueco *elegido = NULL;

    pthread_mutex_lock(&mutex_segment);

    t_list_iterator *it = list_iterator_create(huecos_libres);
    while (list_iterator_has_next(it))
    {
        t_hueco *actual = list_iterator_next(it);
        if (actual->tamanio >= tamanio_requerido)
        {
            if (strcmp(algoritmo, "FIRST") == 0)
            {
                elegido = actual;
                break;
            }
            else if (strcmp(algoritmo, "BEST") == 0)
            {
                if (elegido == NULL || actual->tamanio < elegido->tamanio)
                    elegido = actual;
            }
            else if (strcmp(algoritmo, "WORST") == 0)
            {
                if (elegido == NULL || actual->tamanio > elegido->tamanio)
                    elegido = actual;
            }
        }
    }
    list_iterator_destroy(it);

    if (elegido == NULL)
    {
        pthread_mutex_unlock(&mutex_segment);
        return -1;
    }

    int base_asignada = elegido->base;
    elegido->base += tamanio_requerido;
    elegido->tamanio -= tamanio_requerido;

    if (elegido->tamanio == 0)
    {
        list_remove_element(huecos_libres, elegido);
        pthread_mutex_unlock(&mutex_segment);
        free(elegido); // free fuera del mutex está bien: ya no está en la lista
    }
    else
    {
        pthread_mutex_unlock(&mutex_segment);
    }

    return base_asignada;
}
int calcular_tamanio()
{
    int tamanio_total_memoria = 0;
    pthread_mutex_lock(&mutex_segment);

    t_list_iterator *it = list_iterator_create(huecos_libres);
    while (list_iterator_has_next(it))
    {
        t_hueco *actual = list_iterator_next(it);
        tamanio_total_memoria += actual->tamanio;
    }
    list_iterator_destroy(it);
    pthread_mutex_unlock(&mutex_segment);

    return tamanio_total_memoria;
}
void eliminar_segmento(t_list *content, int socket)
{
    int pid = *(int *)list_get(content, 0);
    int id = *(int *)list_get(content, 1);
    bool cmpid(void *elem)
    {
        t_segmento *seg = (t_segmento *)elem;
        return seg->id == id;
    }
    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proceso = dictionary_get(procesos_activos, pid_str);
    if (proceso == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        list_destroy_and_destroy_elements(content, free);
        return;
    }
    t_segmento *segmento = list_remove_by_condition(proceso->contexto.tabla_segmentos, cmpid);

    if (segmento != NULL)
    {
        if (segmento->base == -1)
        {
            char seg_id_str[10];
            sprintf(seg_id_str, "%d", segmento->id);
            void *removed = dictionary_remove(proceso->segmentos_swap, seg_id_str);
            if (removed != NULL)
                destruir_bloques_swap_seg(removed);
        }
        else
        {
            liberar_hueco(segmento->base, segmento->limite);
        }
        free(segmento);
    }
    pthread_mutex_unlock(&mutex_procesos);

    t_paquete *resp_paq = crear_paquete();
    resp_paq->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp_paq);
    eliminar_paquete(resp_paq);

    list_destroy_and_destroy_elements(content, free);
}

int asignar_segmento(int pid, int tamanio, int id, char *algoritmo)
{
    int base_asignada = buscar_hueco(tamanio, algoritmo);

    if (base_asignada == -1)
    {
        log_warning(logger_memory, "No hay espacio para segmento de %d bytes", tamanio);
        int tamanio_memoria = calcular_tamanio();
        if (tamanio_memoria > tamanio)
        {
            return COMPACTACION_NECESARIA;
        }
        else
        {
            return SIN_ESPACIO_MEMORIA;
        }
    }

    t_segmento *nuevo_seg = malloc(sizeof(t_segmento));
    nuevo_seg->id = id;
    nuevo_seg->base = base_asignada;
    nuevo_seg->limite = tamanio;

    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);
    if (proc != NULL)
    {
        list_add(proc->contexto.tabla_segmentos, nuevo_seg);
        pthread_mutex_unlock(&mutex_procesos);
        return 1;
    }
    else
    {
        pthread_mutex_unlock(&mutex_procesos);
        liberar_hueco(base_asignada, tamanio);
        free(nuevo_seg);
        return -1;
    }
}
bool comparar_por_base(void *a, void *b)
{
    return ((t_segmento *)a)->base < ((t_segmento *)b)->base;
}
int compactacion()
{
    int base_actual = 0;
    t_list *todos_los_segmentos = list_create();
    pthread_mutex_lock(&mutex_procesos);
    t_list *llaves_de_procesos = dictionary_keys(procesos_activos);

    for (int i = 0; i < list_size(llaves_de_procesos); i++)
    {
        char *key = list_get(llaves_de_procesos, i);
        t_proceso_memoria *proc = dictionary_get(procesos_activos, key);
        if (proc != NULL)
        {
            for (int j = 0; j < list_size(proc->contexto.tabla_segmentos); j++)
            {
                t_segmento *seg = list_get(proc->contexto.tabla_segmentos, j);
                if (seg->base != -1)
                {
                    list_add(todos_los_segmentos, seg);
                }
            }
        }
    }

    list_sort(todos_los_segmentos, comparar_por_base);
    pthread_mutex_unlock(&mutex_procesos); // BUG-11: Liberamos mutex_procesos antes de I/O de red para evitar deadlock

    for (int k = 0; k < list_size(todos_los_segmentos); k++)
    {
        t_segmento *segment = list_get(todos_los_segmentos, k);

        int base_vieja = segment->base;

        if (base_vieja == base_actual)
        {
            base_actual += segment->limite;
            continue;
        }
        t_dir_fisica dir_vieja;
        dir_vieja.base = base_vieja;
        dir_vieja.offset = 0;
        char *datos_a_mover = leer_bytes_mstick(&dir_vieja, segment->limite);
        
        pthread_mutex_lock(&mutex_procesos);
        segment->base = base_actual;
        pthread_mutex_unlock(&mutex_procesos);
        
        if (datos_a_mover != NULL) {
            mandar_segmento_stick(segment, (void *)datos_a_mover);
            free(datos_a_mover);
        } else {
            log_error(logger_memory, "No se pudo leer el segmento %d para compactar. MStick desconectado.", segment->id);
        }
        base_actual += segment->limite;
    }
    // pthread_mutex_unlock(&mutex_procesos); ya lo liberamos antes

    pthread_mutex_lock(&mutex_segment);
    list_clean_and_destroy_elements(huecos_libres, free);
    t_hueco *hueco_final = malloc(sizeof(t_hueco));
    hueco_final->base = base_actual;
    hueco_final->tamanio = total_mem_size - base_actual;
    list_add(huecos_libres, hueco_final);
    pthread_mutex_unlock(&mutex_segment);

    list_destroy(todos_los_segmentos);
    list_destroy(llaves_de_procesos);// BUG-12: Liberar strings de las keys
    return COMPACTACION_OK;
}

int mmu_traducir(uint32_t dir_logica_cruda, int tamanio, t_list* tabla_segmentos, t_dir_fisica* dir_fisica) {
    int id_segmento = dir_logica_cruda / segment_max_size;
    int offset      = dir_logica_cruda % segment_max_size;

    for (int i = 0; i < list_size(tabla_segmentos); i++) {
        t_segmento* seg = list_get(tabla_segmentos, i);
        if (seg->id == id_segmento) {
            if (offset + tamanio <= seg->limite) {
                dir_fisica->base   = seg->base;
                dir_fisica->offset = offset;
                return 1; // OK
            }
            return 0; // offset + tamaño excede el límite
        }
    }
    return 0; // segmento no existe
}


void enviar_paquete_scheduler(t_paquete* paquete) {
    pthread_mutex_lock(&mutex_socket_scheduler);
    enviar_paquete(paquete, socket_scheduler);
    pthread_mutex_unlock(&mutex_socket_scheduler);
}