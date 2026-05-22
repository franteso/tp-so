#include "segmentacion.h"

bool comparar_huecos_por_base(void* a, void* b) {
    t_hueco* hueco_a = (t_hueco*) a;
    t_hueco* hueco_b = (t_hueco*) b;
    return hueco_a->base <= hueco_b->base;
}

void liberar_hueco(int base, int tamanio) {
    t_hueco* nuevo = malloc(sizeof(t_hueco));
    nuevo->base = base;
    nuevo->tamanio = tamanio;
    // Las commons se encargan de meter el hueco en el lugar exacto!
    list_add_sorted(huecos_libres, nuevo, comparar_huecos_por_base);
    // Consolidamos para fusionar si quedó al lado de otro
    consolidar_huecos(huecos_libres);
}

void consolidar_huecos(t_list* lista) {
    for (int i = 0; i < list_size(lista) - 1; ) {
        t_hueco* actual = list_get(lista, i);
        t_hueco* siguiente = list_get(lista, i + 1);
        if (actual->base + actual->tamanio == siguiente->base) {
            actual->tamanio += siguiente->tamanio;
            list_remove_and_destroy_element(lista, i + 1, free);
            // No incrementamos i porque actual fusionado podría 
            // ser adyacente al nuevo siguiente elemento.
        } else {
            i++;
        }
    }
}
