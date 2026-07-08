#include "op_KM.h"
#include "segmentacion.h"
#include "com_stick_swap.h"
#include "procesos.h"
#include "iniciar_conexiones_kernel_memory.h"

void op_fetch_instruccion(t_list *paquete, int socket_cliente)
{
    int pid = *(int *)list_get(paquete, 0);
    int pc = *(int *)list_get(paquete, 1);

    usleep(instruction_delay * 1000);

    char *inst_mock = "EXIT";
    char *instruc = NULL;
    pthread_mutex_lock(&mutex_procesos);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);

    if (proc != NULL && pc < list_size(proc->instrucciones))
    {
        instruc = strdup(list_get(proc->instrucciones, pc)); // por si alguien llegara a liberar la memoria del proceso antes de que el hilo llegue al send
    }
    pthread_mutex_unlock(&mutex_procesos);

    if (instruc != NULL)
    {
        inst_mock = instruc;
    }
    else
    {
        log_error(logger_memory, "## PID: %d - No se encontro la instrucción en la posicion %d", pid, pc);
    }
    log_info(logger_memory, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, inst_mock);

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_INSTRUCCION;
    agregar_a_paquete(resp, inst_mock, strlen(inst_mock) + 1);
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);

    list_destroy_and_destroy_elements(paquete, free);
    free(instruc);
}

void op_leer_memoria(t_list *paquete, int socket_cliente)
{
    int pid = *(int *)list_get(paquete, 0);
    uint32_t dir_logica = *(uint32_t *)list_get(paquete, 1);
    int tamanio = *(int *)list_get(paquete, 2);

    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);

    if (proc == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger_memory, "PID: %d no encontrado al leer", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    // TRADUCCIÓN TARDÍA (Late Binding): usamos la tabla de segmentos ACTUALIZADA
    t_dir_fisica dir_fisica;
    int traduccion_ok = mmu_traducir(dir_logica, tamanio, proc->contexto.tabla_segmentos, &dir_fisica);
    pthread_mutex_unlock(&mutex_procesos);

    if (!traduccion_ok) {
        log_error(logger_memory, "## PID: %d - SEG_FAULT en lectura. Dir Lógica: %d", pid, dir_logica);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    log_info(logger_memory, "## PID: %d - Lectura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica.base + dir_fisica.offset, tamanio);
    char *bytes_leidos = leer_bytes_mstick(&dir_fisica, tamanio);

    if (bytes_leidos == NULL)
    {
        log_error(logger_memory, "PID: %d - Fallo al leer de MStick (desconectado?)", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    agregar_a_paquete(resp, bytes_leidos, tamanio);
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);
    free(bytes_leidos);
    list_destroy_and_destroy_elements(paquete, free);
}

void op_escribir_memoria(t_list *paquete, int socket_cliente)
{
    int pid = *(int *)list_get(paquete, 0);
    uint32_t dir_logica = *(uint32_t *)list_get(paquete, 1);
    int tamanio = *(int *)list_get(paquete, 2);
    char *bytes_escribir = (char *)list_get(paquete, 3);

    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);

    if (proc == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger_memory, "PID: %d no encontrado al escribir", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    // TRADUCCIÓN TARDÍA (Late Binding): usamos la tabla de segmentos ACTUALIZADA
    t_dir_fisica dir_fisica;
    int traduccion_ok = mmu_traducir(dir_logica, tamanio, proc->contexto.tabla_segmentos, &dir_fisica);
    pthread_mutex_unlock(&mutex_procesos);

    if (!traduccion_ok) {
        log_error(logger_memory, "## PID: %d - SEG_FAULT en escritura. Dir Lógica: %d", pid, dir_logica);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    log_info(logger_memory, "## PID: %d - Escritura - Dir. Física: %d - Tamaño: %d", pid, dir_fisica.base + dir_fisica.offset, tamanio);
    int resultado_escritura = escribir_bytes_mstick(&dir_fisica, tamanio, bytes_escribir);

    if (resultado_escritura == -1)
    {
        log_error(logger_memory, "PID: %d - Fallo al escribir en MStick (desconectado?)", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = PROCESO_SEG_FAULT;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);
    list_destroy_and_destroy_elements(paquete, free);
}

int agregar_memoria(int sizeM, int socket_cliente, char* ip, char* puerto)
{
    t_mem_stick *nuevaMemoria = (t_mem_stick *)malloc(sizeof(t_mem_stick));
    nuevaMemoria->tamanio = sizeM;
    nuevaMemoria->socket = socket_cliente;
    strncpy(nuevaMemoria->ip, ip, 15);
    nuevaMemoria->ip[15] = '\0';
    strncpy(nuevaMemoria->puerto, puerto, 9);
    nuevaMemoria->puerto[9] = '\0';
    pthread_mutex_init(&nuevaMemoria->mutex_socket, NULL);

    pthread_mutex_lock(&mutex_sticks);
    nuevaMemoria->base = total_mem_size;
    total_mem_size += sizeM;
    list_add(sticks_conectados, nuevaMemoria);
    pthread_mutex_unlock(&mutex_sticks);

    t_hueco *nuevo_hueco = malloc(sizeof(t_hueco));
    nuevo_hueco->base = nuevaMemoria->base;
    nuevo_hueco->tamanio = sizeM;
    pthread_mutex_lock(&mutex_segment);
    list_add_sorted(huecos_libres, nuevo_hueco, comparar_huecos_por_base_minimo);
    consolidar_huecos(huecos_libres);
    
    pthread_mutex_unlock(&mutex_segment);

    log_info(logger_memory, "## Memory Stick de %d bytes Conectada", sizeM);

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = NOTIFICACION_MEMORIA;
    agregar_a_paquete(resp, &sizeM, sizeof(int));
    enviar_paquete_eventos_scheduler(resp);
    eliminar_paquete(resp);

    return nuevaMemoria->base;
}

void crear_segmento(t_list *contenido, int socket)
{
    int pid = *(int *)list_get(contenido, 0);
    int id_segmento = *(int *)list_get(contenido, 1);
    int tamanio_segmento = *(int *)list_get(contenido, 2);
    int resp = asignar_segmento(pid, tamanio_segmento, id_segmento, allocation_strategy);
    if (resp == COMPACTACION_NECESARIA)
    {

        log_info(logger_memory, "Compactacion necesaria, enviando al kernell scheduler");
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = COMPACTACION_NECESARIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
    }
    else if (resp == SIN_ESPACIO_MEMORIA)
    {

        log_info(logger_memory, "no hay espacio en memoria, ni con compactacion");
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
    }
    else if (resp == 1)
    {

        log_info(logger_memory, "## PID: %d - Segmento Creado %d - Tamaño: %d", pid, id_segmento, tamanio_segmento);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = RESPUESTA_OK;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
    }
    else if (resp == -1)
    {
        log_error(logger_memory, "PID: %d no encontrado al crear segmento", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
    }
}

void compactar(int socket_cliente)
{
    log_info(logger_memory, "iniciando compactacion");
    usleep(compaction_delay * 1000);
    int resp = compactacion();
    if (resp == COMPACTACION_OK)
    {
        log_info(logger_memory, "COMPACTACION exitosa, informando al scheduler");
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = RESPUESTA_OK;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        /// logica memory stick
    }
    else
    {
        log_error(logger_memory, "ERRor en la compactacion, informando al scheduler");
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = COMPACTACION_MAL;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
    }
}
void suspender_proceso(t_list *contenido, int socket_client)
{
    int pid = *(int *)list_get(contenido, 0);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);

    if (proc != NULL)
    {
        t_list *segmentos = proc->contexto.tabla_segmentos;
        int total_bloques_requeridos = 0;

        for (int i = 0; i < list_size(segmentos); i++)
        {
            t_segmento *segmento = list_get(segmentos, i);
            if (segmento->base != -1 && segmento->limite > 0)
            {
                total_bloques_requeridos += (segmento->limite + block_size - 1) / block_size;
            }
        }
        pthread_mutex_unlock(&mutex_procesos);

        t_list *bloques_reservados = list_create();
        pthread_mutex_lock(&mutex_swap);
        for (int i = 0; i < total_bloques_swap && list_size(bloques_reservados) < total_bloques_requeridos; i++)
        {
            if (swap_bloques_libres[i])
            {
                swap_bloques_libres[i] = false;
                int *b = malloc(sizeof(int));
                *b = i;
                list_add(bloques_reservados, b);
            }
        }
        pthread_mutex_unlock(&mutex_swap);

        if (list_size(bloques_reservados) < total_bloques_requeridos)
        {
            log_error(logger_memory, "## PID: %d - Sin espacio libre en SWAP. Suspensión abortada.", proc->pid);

            pthread_mutex_lock(&mutex_swap);
            for (int i = 0; i < list_size(bloques_reservados); i++)
            {
                int block_id = *(int *)list_get(bloques_reservados, i);
                swap_bloques_libres[block_id] = true;
            }
            pthread_mutex_unlock(&mutex_swap);
            list_destroy_and_destroy_elements(bloques_reservados, free);

            t_paquete *resp = crear_paquete();
            resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
            enviar_paquete_scheduler(resp);
            eliminar_paquete(resp);
            list_destroy_and_destroy_elements(contenido, free);
            return;
        }

        int indice_reserva = 0;
        for (int i = 0; i < list_size(segmentos); i++)
        {
            t_segmento *segmento = list_get(segmentos, i);
            if (segmento->base != -1 && segmento->limite > 0)
            {
                int cant_bloques = (segmento->limite + block_size - 1) / block_size;
                t_list *bloques_asignados = list_create();
                for (int j = 0; j < cant_bloques; j++)
                {
                    list_add(bloques_asignados, list_get(bloques_reservados, indice_reserva++));
                }
                mandar_segmento_swap(proc, segmento, bloques_asignados);
            }
        }
        list_destroy(bloques_reservados);
    }
    else
    {
        pthread_mutex_unlock(&mutex_procesos);
    }

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);

    list_destroy_and_destroy_elements(contenido, free);
}

void dessuspender_proceso(t_list *contenido, int socket_client)
{
    int pid = *(int *)list_get(contenido, 0);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria *proc = dictionary_get(procesos_activos, pid_str);
    if (proc == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger_memory, "PID: %d no encontrado para des-suspender", pid);
        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
        return;
    }
    t_list *segmentos = proc->contexto.tabla_segmentos;
    log_info(logger_memory, "## PID: %d - Solicitud de Des-suspensión recibida.", pid);

    int total_requerido = 0;
    for (int i = 0; i < list_size(segmentos); i++)
    {
        t_segmento *segmento = list_get(segmentos, i);
        if (segmento->base == -1 && segmento->limite > 0)
        {
            total_requerido += segmento->limite;
        }
    }
    /////////////por si llega a no haber memoria
    int total_libre = calcular_tamanio();
    if (total_libre < total_requerido)
    {
        log_error(logger_memory, "## PID: %d - Sin espacio total en memoria principal. Requerido: %d, Libre: %d",
                  pid, total_requerido, total_libre);
        pthread_mutex_unlock(&mutex_procesos);

        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
        return;
    }
    /////////////por si hace falta compactar
    t_list *asignados_temporalmente = list_create();
    bool requiere_compactacion = false;

    for (int i = 0; i < list_size(segmentos); i++)
    {
        t_segmento *segmento = list_get(segmentos, i);

        if (segmento->base == -1 && segmento->limite > 0)
        {
            int nueva_base = buscar_hueco(segmento->limite, allocation_strategy);

            if (nueva_base == -1)
            {
                requiere_compactacion = true;
                break; // Detener asignación e iniciar Rollback
            }

            // Asignación temporal exitosa
            segmento->base = nueva_base;
            list_add(asignados_temporalmente, segmento);
        }
    }
    //////////si necesitamos compactar
    if (requiere_compactacion)
    {
        log_warning(logger_memory, "## PID: %d - Espacio contiguo insuficiente. desasignando  %d segmentos.",
                    pid, list_size(asignados_temporalmente));

        // Deshacemos las asignaciones hechas hasta el momento en este bucle
        for (int j = 0; j < list_size(asignados_temporalmente); j++)
        {
            t_segmento *seg_temp = list_get(asignados_temporalmente, j);
            liberar_hueco(seg_temp->base, seg_temp->limite);
            seg_temp->base = -1; // Retorna al estado SWAP
        }
        list_destroy(asignados_temporalmente);
        pthread_mutex_unlock(&mutex_procesos);

        t_paquete *resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete_scheduler(resp);
        eliminar_paquete(resp);

        list_destroy_and_destroy_elements(contenido, free);
        return;
    }

    // dessuspendemos
    list_destroy(asignados_temporalmente);
    int cant_segmentos = list_size(segmentos);
    pthread_mutex_unlock(&mutex_procesos);

    for (int i = 0; i < cant_segmentos; i++)
    {
        t_segmento *segmento = list_get(segmentos, i);
        pedir_segmento_swap(proc, segmento);
    }

    log_info(logger_memory, "## PID: %d - Proceso Des-suspendido de forma exitosa.", pid);

    t_paquete *resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete_scheduler(resp);
    eliminar_paquete(resp);

    list_destroy_and_destroy_elements(contenido, free);
}

void op_enviar_contexto(t_list *paquete, int socket)
{
    int pid = *(int*) list_get(paquete,0);
    char pid_str[10];
    sprintf(pid_str,"%d",pid);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proc = dictionary_get(procesos_activos,pid_str);

    if (proc == NULL)
    {
        pthread_mutex_unlock(&mutex_procesos);
        log_error(logger_memory, "## PID: %d - Proceso no encontrado al enviar contexto", pid);
        t_paquete* respuesta = crear_paquete();
        respuesta->codigo_operacion = RESPUESTA_CONTEXTO;
        int cant_segmentos = 0;
        agregar_a_paquete(respuesta, &cant_segmentos, sizeof(int));
        enviar_paquete(respuesta, socket);
        eliminar_paquete(respuesta);
        list_destroy_and_destroy_elements(paquete, free);
        return;
    }

    t_paquete* respuesta = crear_paquete();
    respuesta->codigo_operacion=RESPUESTA_CONTEXTO;
    int cant_segmentos = list_size(proc->contexto.tabla_segmentos);
    agregar_a_paquete(respuesta,&cant_segmentos,sizeof(int));
    for (int i = 0; i< cant_segmentos;i++)
    {
        t_segmento* seg = list_get(proc->contexto.tabla_segmentos,i);
        agregar_a_paquete(respuesta,seg,sizeof(t_segmento));
    }
     pthread_mutex_unlock(&mutex_procesos);
    enviar_paquete(respuesta,socket);

    eliminar_paquete(respuesta);
    list_destroy_and_destroy_elements(paquete, free);
}

void op_actualizar_contexto(t_list* paquete, int socket_cliente) {
    int pid = *(int*)list_get(paquete, 0);
    t_registro* nuevos_registros = (t_registro*)list_get(paquete, 1);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proc = dictionary_get(procesos_activos, pid_str);
    
    if (proc != NULL) {
        memcpy(&(proc->contexto.registros), nuevos_registros, sizeof(t_registro));
        log_info(logger_memory, "## PID: %d - Contexto Actualizado", pid);
    }
    pthread_mutex_unlock(&mutex_procesos);

    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);
    
    list_destroy_and_destroy_elements(paquete, free);
}