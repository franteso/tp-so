#include "op_KM.h"
#include "segmentacion.h"
#include "com_stick_swap.h"


void op_crear_proceso(t_list* paquete, int socket_cliente) {
    int pid = *(int*)list_get(paquete, 0);
    char* path = (char*)list_get(paquete, 1);
    
    log_info(logger_memory, "## PID: %d - Proceso Creado. Path: %s", pid, path);
    
    char full_path[512];
    snprintf(full_path, sizeof(full_path), "%s/%s", scripts_basepath, path);
    
    FILE* file = fopen(full_path, "r");
    if (file == NULL) {
        log_error(logger_memory, "No se pudo abrir el archivo %s", full_path);
    } else {
        t_proceso_memoria* proc = malloc(sizeof(t_proceso_memoria));
        proc->pid = pid;
        proc->instrucciones = list_create();
        memset(&(proc->contexto.registros), 0, sizeof(t_registro));
        proc->contexto.tabla_segmentos = list_create();
        proc->segmentos_swap = dictionary_create();

        char* line = NULL;
        size_t len = 0;
        ssize_t read;

        while ((read = getline(&line, &len, file)) != -1) {
            if (line[read - 1] == '\n') {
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
    }

    int ok = 1;
    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    agregar_a_paquete(resp, &ok, sizeof(int));
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);
    list_destroy_and_destroy_elements(paquete, free);
}

void op_fetch_instruccion(t_list* paquete, int socket_cliente) {
    int pid = *(int*)list_get(paquete, 0);
    int pc = *(int*)list_get(paquete, 1);
    
    usleep(instruction_delay * 1000);
    
    char* inst_mock = "EXIT"; 
    char* instruc = NULL;
    pthread_mutex_lock(&mutex_procesos);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    t_proceso_memoria* proc = dictionary_get(procesos_activos, pid_str);
    
    if (proc != NULL && pc < list_size(proc->instrucciones)) {
        instruc = strdup(list_get(proc->instrucciones, pc));//por si alguien llegara a liberar la memoria del proceso antes de que el hilo llegue al send
    }
    pthread_mutex_unlock(&mutex_procesos);
    
    if(instruc != NULL)
    {
        inst_mock = instruc;
    }
    else
    {
        log_error(logger_memory, "## PID: %d - No se encontro la instrucción en la posicion %d", pid, pc);
    }    
    log_info(logger_memory, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, pc, inst_mock);
    
    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_INSTRUCCION;
    agregar_a_paquete(resp, inst_mock, strlen(inst_mock) + 1);
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);
    
    list_destroy_and_destroy_elements(paquete, free);
    free(instruc);
}

void op_leer_memoria(t_list* paquete, int socket_cliente) {
    // MOCK
    log_info(logger_memory, "## PID: MOCK - Lectura - Dir. Física: 0 - Tamaño: 0");
    int segment_id      = *(int*)list_get(paquete,0);
    int offset          = *(int*)list_get(paquete,1);
    int tamanio         = *(int*)list_get(paquete,2);

    bool cmpid(void* elem) {
    t_segmento* seg = (t_segmento*) elem;
    return seg->id == id;
    }
    
    pthread_mutex_lock(&mutex_segment);

    int hueco_seg = list_get_by_condition(sticks_conectados,cmpid);
    t_hueco* stick_seg = list_get(sticks_conectados,hueco_seg);

    







    ////respuesta a kernell scheduler
    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);
    list_destroy_and_destroy_elements(paquete, free);
}

void op_escribir_memoria(t_list* paquete, int socket_cliente) {
    // MOCK
    log_info(logger_memory, "## PID: MOCK - Escritura - Dir. Física: 0 - Tamaño: 0");
    int ok = 1;
    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    agregar_a_paquete(resp, &ok, sizeof(int));
    enviar_paquete(resp, socket_cliente);
    eliminar_paquete(resp);
    list_destroy_and_destroy_elements(paquete, free);
}

void agregar_memoria(t_list* paquete, int socket_cliente){
    int sizeM = *(int*) list_get(paquete,0);

    t_mem_stick* nuevaMemoria = (t_mem_stick*) malloc(sizeof(t_mem_stick));
    nuevaMemoria -> tamanio = sizeM;
    nuevaMemoria -> socket  = socket_cliente;

    pthread_mutex_lock(&mutex_sticks);
    nuevaMemoria -> base    = total_mem_size;
    total_mem_size += sizeM;
    list_add(sticks_conectados,nuevaMemoria);
    pthread_mutex_unlock(&mutex_sticks);

    t_hueco* nuevo_hueco = malloc(sizeof(t_hueco));
    nuevo_hueco->base = nuevaMemoria->base;
    nuevo_hueco->tamanio = sizeM;
    pthread_mutex_lock(&mutex_segment);
    list_add_sorted(huecos_libres, nuevo_hueco, comparar_huecos_por_base_minimo);
    pthread_mutex_unlock(&mutex_segment);

    log_info(logger_memory, "## Memory Stick of %d bytes Connected", sizeM);
    list_destroy_and_destroy_elements(paquete, free);



    t_paquete* resp = crear_paquete();
    resp ->codigo_operacion = NOTIFICACION_MEMORIA;
    agregar_a_paquete(resp,&sizeM,sizeof(int));
    enviar_paquete(resp,socket_scheduler);
    eliminar_paquete(resp);
}

void crear_segmento(t_list* contenido, int socket)
{
    int pid              = *(int*) list_get (contenido,0);
    int id_segmento      = *(int*) list_get (contenido,1);
    int tamanio_segmento = *(int*) list_get (contenido,2);
    int resp = asignar_segmento(pid,tamanio_segmento,id_segmento,allocation_strategy);
    if (resp == COMPACTACION_NECESARIA) {

        log_info(logger_memory,"Compactacion necesaria, enviando al kernell scheduler");    
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = COMPACTACION_NECESARIA;
        enviar_paquete(resp,socket_scheduler);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);

    } else if(resp == SIN_ESPACIO_MEMORIA) {

        log_info(logger_memory,"no hay espacio en memoria, ni con compactacion");    
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete(resp,socket_scheduler);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);

    } else if(resp == 1) {

        log_info(logger_memory, "## PID: %d - Segmento Creado %d - Tamaño: %d", pid, id_segmento, tamanio_segmento);   
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = RESPUESTA_OK;
        enviar_paquete(resp,socket_scheduler);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
    }

}

void compactar(int socket_cliente) {
    log_info(logger_memory,"iniciando compactacion");
    usleep(compaction_delay * 1000);
    int resp =  compactacion();
    if (resp == COMPACTACION_OK ) {
        log_info(logger_memory,"COMPACTACION exitosa, informando al scheduler");
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = RESPUESTA_OK;
        enviar_paquete(resp,socket_scheduler);
        eliminar_paquete(resp);
        ///logica memory stick
    } else {
        log_error(logger_memory,"ERRor en la compactacion, informando al scheduler");
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = COMPACTACION_MAL;
        enviar_paquete(resp,socket_scheduler);
        eliminar_paquete(resp);
    }

}
void suspender_proceso(t_list* contenido, int socket_client) {
    int pid = *(int*) list_get(contenido, 0);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proc = dictionary_get(procesos_activos, pid_str);

    if (proc != NULL) {
        t_list* segmentos = proc->contexto.tabla_segmentos;
        for (int i = 0; i < list_size(segmentos); i++) {
            t_segmento* segmento = list_get(segmentos, i);
            mandar_segmento_swap(proc, segmento);
        }
    }
    pthread_mutex_unlock(&mutex_procesos);


    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete(resp, socket_client);
    eliminar_paquete(resp);

    list_destroy_and_destroy_elements(contenido, free);
}

void dessuspender_proceso(t_list* contenido, int socket_client) {
    int pid = *(int*) list_get(contenido, 0);
    char pid_str[10];
    sprintf(pid_str, "%d", pid);
    
    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proc = dictionary_get(procesos_activos, pid_str);
    if (proc == NULL) {
        pthread_mutex_unlock(&mutex_procesos);
        list_destroy_and_destroy_elements(contenido, free);
        return;
    }
    t_list* segmentos = proc->contexto.tabla_segmentos;
    log_info(logger_memory, "## PID: %d - Solicitud de Des-suspensión recibida.", pid);

    int total_requerido = 0;
    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* segmento = list_get(segmentos, i);
        if (segmento->base == -1 && segmento->limite > 0) {
            total_requerido += segmento->limite;
        }
    }
/////////////por si llega a no haber memoria
    int total_libre = calcular_tamanio();
    if (total_libre < total_requerido) {
        log_error(logger_memory, "## PID: %d - Sin espacio total en memoria principal. Requerido: %d, Libre: %d", 
                  pid, total_requerido, total_libre);
        pthread_mutex_unlock(&mutex_procesos);
        
        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = SIN_ESPACIO_MEMORIA;
        enviar_paquete(resp, socket_scheduler);
        eliminar_paquete(resp);
        list_destroy_and_destroy_elements(contenido, free);
        return;
    }
/////////////por si hace falta compactar
    t_list* asignados_temporalmente = list_create();
    bool requiere_compactacion = false;

    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* segmento = list_get(segmentos, i);
        
        if (segmento->base == -1 && segmento->limite > 0) {
            int nueva_base = buscar_hueco(segmento->limite, allocation_strategy);
            
            if (nueva_base == -1) {
                requiere_compactacion = true;
                break; // Detener asignación e iniciar Rollback
            }
            
            // Asignación temporal exitosa
            segmento->base = nueva_base;
            list_add(asignados_temporalmente, segmento);
        }
    }
//////////si necesitamos compactar
    if (requiere_compactacion) {
        log_warning(logger_memory, "## PID: %d - Espacio contiguo insuficiente. desasignando  %d segmentos.", 
                    pid, list_size(asignados_temporalmente));

        // Deshacemos las asignaciones hechas hasta el momento en este bucle
        for (int j = 0; j < list_size(asignados_temporalmente); j++) {
            t_segmento* seg_temp = list_get(asignados_temporalmente, j);
            liberar_hueco(seg_temp->base, seg_temp->limite);
            seg_temp->base = -1; // Retorna al estado SWAP
        }
        list_destroy(asignados_temporalmente);
        pthread_mutex_unlock(&mutex_procesos);

        t_paquete* resp = crear_paquete();
        resp->codigo_operacion = COMPACTACION_NECESARIA;
        enviar_paquete(resp, socket_scheduler);
        eliminar_paquete(resp);
        
        list_destroy_and_destroy_elements(contenido, free);
        return;
    }

    // dessuspendemos
    list_destroy(asignados_temporalmente); 

    for (int i = 0; i < list_size(segmentos); i++) {
        t_segmento* segmento = list_get(segmentos, i);
        pedir_segmento_swap(proc, segmento);
    }
    pthread_mutex_unlock(&mutex_procesos);

    log_info(logger_memory, "## PID: %d - Proceso Des-suspendido de forma exitosa.", pid);

 
    t_paquete* resp = crear_paquete();
    resp->codigo_operacion = RESPUESTA_OK;
    enviar_paquete(resp, socket_client);
    eliminar_paquete(resp);

    list_destroy_and_destroy_elements(contenido, free);
}

void iniciar_conexion_swap(t_list* contenido,int socket) {

    socket_swap = socket;
    block_size      = *(int*) list_get(contenido,0);
    file_size       = *(int*) list_get(contenido,1);
    log_info(logger_memory, "## SWAP Conectado - FD: %d - Block Size: %d - File Size: %d", socket, block_size, file_size);
    pthread_mutex_init(&mutex_swap, NULL);

    pthread_mutex_lock(&mutex_swap);

    total_bloques_swap = file_size / block_size;
    swap_bloques_libres = (bool*) malloc(sizeof(bool) * total_bloques_swap);
    for (int i = 0; i<total_bloques_swap; i++) {
        swap_bloques_libres[i] = true;
    }
    
    pthread_mutex_unlock(&mutex_swap);

    list_destroy_and_destroy_elements(contenido, free);
}


void destruir_lista_de_bloques(void* elemento) {
    t_list* lista = (t_list*) elemento;
    list_destroy_and_destroy_elements(lista, free);
}

void finalizar_proceso ( t_list* contenido , int socket) {
    int p_id = *(int*) list_get(contenido,0);

    char pid_str[10];
    sprintf(pid_str, "%d", p_id);

    pthread_mutex_lock(&mutex_procesos);
    t_proceso_memoria* proc = dictionary_get(procesos_activos, pid_str);
    
    if (proc != NULL) {
        for (int i = 0; i < list_size(proc->contexto.tabla_segmentos); i++) {
            t_segmento* seg = list_get(proc->contexto.tabla_segmentos, i);
            liberar_hueco(seg->base, seg->limite);
        }
        dictionary_destroy_and_destroy_elements(proc->segmentos_swap, destruir_lista_de_bloques);
        list_destroy_and_destroy_elements(proc->contexto.tabla_segmentos, free);
        list_destroy_and_destroy_elements(proc->instrucciones, free);
        free(proc);
        dictionary_remove(procesos_activos, pid_str);
    }
    pthread_mutex_unlock(&mutex_procesos);

    list_destroy_and_destroy_elements(contenido, free);

    log_info(logger_memory, "## PID: %d - Proceso Finalizado", p_id);
}