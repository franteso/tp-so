#include "segmentacion.h"

bool comparar_huecos_por_base_minimo(void* a, void* b) {
    t_hueco* hueco_a = (t_hueco*) a;
    t_hueco* hueco_b = (t_hueco*) b;
    return hueco_a->base <= hueco_b->base;
}

void liberar_hueco(int base, int tamanio) {
    t_hueco* nuevo = malloc(sizeof(t_hueco));
    nuevo->base = base;
    nuevo->tamanio = tamanio;

    pthread_mutex_lock(&mutex_segment);
    list_add_sorted(huecos_libres, nuevo, comparar_huecos_por_base_minimo);
    consolidar_huecos(huecos_libres);   
    pthread_mutex_unlock(&mutex_segment);
}

void consolidar_huecos(t_list* lista) {
    for (int i = 0; i < list_size(lista) - 1; ) {
        t_hueco* actual    = list_get(lista, i);
        t_hueco* siguiente = list_get(lista, i + 1);
        if (actual->base + actual->tamanio == siguiente->base) {
            actual->tamanio += siguiente->tamanio;
            list_remove_and_destroy_element(lista, i + 1, free);
        } else {
            i++;
        }
    }
}

int buscar_hueco(int tamanio_requerido, char* algoritmo) {
    t_hueco* elegido = NULL;

    pthread_mutex_lock(&mutex_segment);

    t_list_iterator* it = list_iterator_create(huecos_libres);
    while (list_iterator_has_next(it)) {
        t_hueco* actual = list_iterator_next(it);
        if (actual->tamanio >= tamanio_requerido) {
            if (strcmp(algoritmo, "FIRST") == 0) {
                elegido = actual;
                break;
            } else if (strcmp(algoritmo, "BEST") == 0) {
                if (elegido == NULL || actual->tamanio < elegido->tamanio)
                    elegido = actual;
            } else if (strcmp(algoritmo, "WORST") == 0) {
                if (elegido == NULL || actual->tamanio > elegido->tamanio)
                    elegido = actual;
            }
        }
    }
    list_iterator_destroy(it);

    if (elegido == NULL) {
        pthread_mutex_unlock(&mutex_segment);
        return -1;
    }

    int base_asignada = elegido->base;
    elegido->base    += tamanio_requerido;
    elegido->tamanio -= tamanio_requerido;

    if (elegido->tamanio == 0) {
        list_remove_element(huecos_libres, elegido);
        pthread_mutex_unlock(&mutex_segment);
        free(elegido);          // free fuera del mutex está bien: ya no está en la lista
    } else {
        pthread_mutex_unlock(&mutex_segment);
    }

    return base_asignada;
}
bool cmpid (void* elem)
{
    t_segmento* seg = (t_segmento*) elem;
    return seg->id == id; 
}
void eliminar_segmento(t_list* content, int socket)
{
    int pid = *(int*) list_get (content,0);
    int id  = *(int*) list_get (content,1);
bool cmpid(void* elem) {
t_segmento* seg = (t_segmento*) elem;
return seg->id == id;
}
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proceso = dictionary_get(procesos_activos,pid_str);
    t_segmento* segmento = list_remove_by_condition(proceso->contexto.tabla_segmentos,cmpid);
    pthread_mutex_unlock(&mutex_procesos);
    liberar_hueco(segmento->base,segmento->limite);
    free (segmento);
    list_destroy_and_destroy_elements(content,free);

}
