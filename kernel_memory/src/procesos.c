#include "procesos.h"
#include "segmentacion.h"
#include "iniciar_conexiones_kernel_memory.h"

static void destruir_lista_de_bloques(void *elemento)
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

void op_crear_proceso(t_list *paquete, int socket_cliente)
{
    int pid = *(int *)list_get(paquete, 0);
    char *path = (char *)list_get(paquete, 1);

    log_info(logger_memory, "## PID: %d - Proceso Creado. Path: %s", pid, path);

    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", scripts_basepath, path);

    FILE *file = fopen(full_path, "r");
    if (file == NULL)
    {
        log_error(logger_memory, "No se pudo abrir el archivo %s", full_path);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    t_proceso_memoria *proc = malloc(sizeof(t_proceso_memoria));
    proc->pid = pid;
    proc->instrucciones = list_create();
    memset(&(proc->contexto.registros), 0, sizeof(t_registro));
    proc->contexto.tabla_segmentos = list_create();
    proc->segmentos_swap = dictionary_create();

    char *line = NULL;
    size_t len = 0;
    ssize_t read;

    while ((read = getline(&line, &len, file)) != -1)
    {
        if (line[read - 1] == '\n')
        {
            line[read - 1] = '\0';
        }
        list_add(proc->instrucciones, strdup(line));
    }
    free(line);
    fclose(file);

    pthread_mutex_lock(&mutex_procesos);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    dictionary_put(procesos_activos, pid_str, proc);
    pthread_mutex_unlock(&mutex_procesos);

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);
    list_destroy_and_destroy_elements(paquete, free);
    log_info(logger_memory,"se mando confirmacion al scheduler");
}

void finalizar_proceso(t_list *contenido, int socket)
{
    int p_id = *(int *)list_get(contenido, 0);

    char pid_str[10];
    sprintf(pid_str, "%d", p_id);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);

    if (proc != NULL)
    {
        for (int i = 0; i < list_size(proc->contexto.tabla_segmentos); i++)
        {
            t_segmento *seg = list_get(proc->contexto.tabla_segmentos, i);
            if (seg->base != -1)
            {
                liberar_hueco(seg->base, seg->limite);
            }
        }
        dictionary_destroy_and_destroy_elements(proc->segmentos_swap, destruir_lista_de_bloques);
        list_destroy_and_destroy_elements(proc->contexto.tabla_segmentos, free);
        list_destroy_and_destroy_elements(proc->instrucciones, free);
        free(proc);
        dictionary_remove(procesos_activos, pid_str);
    }
    pthread_mutex_unlock(&mutex_procesos);

    list_destroy_and_destroy_elements(contenido, free);

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);

    log_info(logger_memory, "## PID: %d - Proceso Finalizado", p_id);
}
