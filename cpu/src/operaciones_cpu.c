#include "cpu_gestor.h"
#include "utils.h"
#include "operaciones_cpu.h"
#include <commons/string.h>
#include <string.h>

int ejecutar_proceso_en_cpu(int pid)
{
    int seguir = 1;
    while (seguir)
    {
        char *instruccion = fetch_instruccion(pid, registros_cpu.PC);
        seguir = decode_execute(instruccion);
        free(instruccion);
        int motivo = check_interrupt();
        if (seguir && motivo)
        {
            motivo_salida = motivo;
            seguir = 0;
        }
    }
    return motivo_salida;
}

const char* motivo_a_string(int motivo) {
    switch (motivo) {
        case SYSCALL_SLEEP:         return "SYSCALL_SLEEP";
        case SYSCALL_EXIT:          return "SYSCALL_EXIT";
        case SYSCALL_INIT_PROC:     return "SYSCALL_INIT_PROC";
        case SYSCALL_MEM_ALLOC:     return "SYSCALL_MEM_ALLOC";
        case SYSCALL_MEM_FREE:      return "SYSCALL_MEM_FREE";
        case SYSCALL_MUTEX_CREATE:  return "SYSCALL_MUTEX_CREATE";
        case SYSCALL_MUTEX_LOCK:    return "SYSCALL_MUTEX_LOCK";
        case SYSCALL_MUTEX_UNLOCK:  return "SYSCALL_MUTEX_UNLOCK";
        case SYSCALL_STDIN:         return "SYSCALL_STDIN";
        case SYSCALL_STDOUT:        return "SYSCALL_STDOUT";
        case PROCESO_SEG_FAULT:     return "PROCESO_SEG_FAULT";
        case INTERRUPCION_QUANTUM:  return "INTERRUPCION_QUANTUM";
        case INTERRUPCION_DESALOJO: return "INTERRUPCION_DESALOJO";
        case INTERRUPCION_COMPACTACION: return "INTERRUPCION_COMPACTACION";
        default:                    return "DESCONOCIDO";
    }
}

void devolver_proceso(int pid, int motivo)
{
    t_paquete* actualizacion = crear_paquete();
    actualizacion->codigo_operacion = ACTUALIZAR_CONTEXTO;
    agregar_a_paquete(actualizacion, &pid, sizeof(int));
    agregar_a_paquete(actualizacion, &registros_cpu, sizeof(t_registro));
    enviar_paquete(actualizacion, socket_memoria);
    eliminar_paquete(actualizacion);
    
    sem_wait(&sem_respuesta_memoria);
    
    t_paquete *paquete = crear_paquete();
    paquete->codigo_operacion = motivo;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &registros_cpu, sizeof(t_registro));

    for (int i = 0; i < cant_parametros; i++)
    {
        agregar_a_paquete(paquete, parametros_syscall[i], strlen(parametros_syscall[i]) + 1);
        free(parametros_syscall[i]);
        parametros_syscall[i] = NULL;
    }
    for (int i = 0; i < 3; i++) {
        if (parametros_syscall[i] != NULL) {
            free(parametros_syscall[i]);
            parametros_syscall[i] = NULL;
        }
    }
    cant_parametros = 0;

    enviar_paquete(paquete, socket_kernel);
    eliminar_paquete(paquete);
    log_info(logger_cpu, "## PID: %d - Retornando a Kernel scheduler. Motivo: %s", pid, motivo_a_string(motivo));
}

void inicializar_registros()
{
    memset(&registros_cpu, 0, sizeof(t_registro));
}

char *fetch_instruccion(int pid, uint32_t pc)
{
    log_info(logger_cpu, "## PID: %d - FETCH - Program Counter: %d", pid, pc);

    t_paquete *paquete = crear_paquete();
    paquete->codigo_operacion = FETCH_INSTRUCCION;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(uint32_t));
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);

    sem_wait(&sem_respuesta_instruccion);

    char *instruccion = strdup(instruccion_recibida);
    free(instruccion_recibida);
    instruccion_recibida = NULL;

    return instruccion;
}

int decode_execute(char *linea_instruccion)
{
    int seguir = 1;
    int pcmarc = 0;
    cant_parametros = 0;
     char* copy_inst = strdup(linea_instruccion);
    string_trim(&copy_inst);
    char **partes = string_split(copy_inst, " ");
    log_info(logger_cpu, "## PID: %d - Ejecutando: %s", pid_a_ejecutar, copy_inst);
    free(copy_inst);

    ////////instrucciones de usuario/////////////
    if (strcmp(partes[0], "SET") == 0)
    {
        escribir_registro(partes[1], atoi(partes[2]));
        if (strcmp(partes[1], "PC") == 0)
            pcmarc = 1;
    }
    else if (strcmp(partes[0], "SUM") == 0)
    {
        uint32_t resultado = leer_registro(partes[1]) + leer_registro(partes[2]);
        escribir_registro(partes[1], resultado);
    }
    else if (strcmp(partes[0], "SUB") == 0)
    {
        uint32_t resultado = leer_registro(partes[1]) - leer_registro(partes[2]);
        escribir_registro(partes[1], resultado);
    }
    else if (strcmp(partes[0], "NOOP") == 0)
    {
        // no hace nada
    }
    else if (strcmp(partes[0], "JNZ") == 0)
    {
        if (leer_registro(partes[1]) != 0)
        {
            registros_cpu.PC = atoi(partes[2]);
            pcmarc = 1;
        }
    }
    else if (strcmp(partes[0], "MOV_IN") == 0)
    {
        uint32_t dir_logica = registros_cpu.SI;
        t_dir_fisica dir_fisica;
        int tamanio_reg = obtener_tamanio_registro(partes[1]);
        if (mmu_traducir(dir_logica, tamanio_reg, &dir_fisica))
        {
            void* ptr_valor = leer_de_memoria(&dir_fisica, tamanio_reg);
            uint32_t valor = 0;
            if (ptr_valor != NULL) {
                memcpy(&valor, ptr_valor, tamanio_reg);
                free(ptr_valor);
            }
            escribir_registro(partes[1], valor);
            log_info(logger_cpu, "## PID: %d - Lectura - Dir. Lógica: %d - Dir. Física: %d - Valor: %u",
                     pid_a_ejecutar, dir_logica, dir_fisica.base + dir_fisica.offset, valor);
        }
        else
        {
            log_error(logger_cpu, "## PID: %d - SEG_FAULT - Dir. Lógica: %d", pid_a_ejecutar, dir_logica);
            motivo_salida = PROCESO_SEG_FAULT;
            seguir = 0;
        }
    }
    else if (strcmp(partes[0], "MOV_OUT") == 0)
    {   
        uint32_t dir_logica = registros_cpu.DI;
        uint32_t valor_a_escribir = leer_registro(partes[1]);
        t_dir_fisica dir_fisica;
        int tamanio_reg = obtener_tamanio_registro(partes[1]);

        int resp = mmu_traducir(dir_logica, tamanio_reg, &dir_fisica);
        if (resp)
        {
            escribir_en_memoria(&dir_fisica, tamanio_reg, &valor_a_escribir);
                    
            log_info(logger_cpu, "## PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %u",
                     pid_a_ejecutar, dir_fisica.base + dir_fisica.offset, valor_a_escribir);
        }
        else
        {
            log_error(logger_cpu, "## PID: %d - SEG_FAULT en MOV_OUT", pid_a_ejecutar);
            motivo_salida = PROCESO_SEG_FAULT;
            seguir = 0;
        }
    }
    else if (strcmp(partes[0], "COPY_MEM") == 0)
    {
        uint32_t tamanio_a_copiar = leer_registro(partes[1]);
        uint32_t dir_logica_origen = registros_cpu.SI;
        uint32_t dir_logica_destino = registros_cpu.DI;
        t_dir_fisica dir_fisica_origen;
        t_dir_fisica dir_fisica_destino;
        int ok_origen = mmu_traducir(dir_logica_origen, tamanio_a_copiar, &dir_fisica_origen);
        int ok_destino = mmu_traducir(dir_logica_destino, tamanio_a_copiar, &dir_fisica_destino);
        if (ok_origen && ok_destino)
        {
            void *datos = leer_de_memoria(&dir_fisica_origen, tamanio_a_copiar);
            log_info(logger_cpu, "## PID: %d - Acción: LEER - Dirección Física: %d - Tamaño: %u",
                     pid_a_ejecutar, dir_fisica_origen.base + dir_fisica_origen.offset, tamanio_a_copiar);
            escribir_en_memoria(&dir_fisica_destino, tamanio_a_copiar, datos);
            log_info(logger_cpu, "## PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Tamaño: %u",
                     pid_a_ejecutar, dir_fisica_destino.base + dir_fisica_destino.offset, tamanio_a_copiar);
            free(datos);
        }
        else
        {
            log_error(logger_cpu, "## PID: %d - SEG_FAULT en COPY_MEM", pid_a_ejecutar);
            motivo_salida = PROCESO_SEG_FAULT;
            seguir = 0;
        }
    }
                else if (strcmp(partes[0], "EXIT") == 0)
                {
                    motivo_salida = SYSCALL_EXIT;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "SLEEP") == 0)
                {
                    motivo_salida = SYSCALL_SLEEP;
                    parametros_syscall[0] = strdup(partes[1]); // tiempo
                    cant_parametros = 1;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "MUTEX_CREATE") == 0)
                {
                    motivo_salida = SYSCALL_MUTEX_CREATE;
                    parametros_syscall[0] = strdup(partes[1]); // nombre mutex
                    cant_parametros = 1;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "MUTEX_LOCK") == 0)
                {
                    motivo_salida = SYSCALL_MUTEX_LOCK;
                    parametros_syscall[0] = strdup(partes[1]); // nombre mutex
                    cant_parametros = 1;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "MUTEX_UNLOCK") == 0)
                {
                    motivo_salida = SYSCALL_MUTEX_UNLOCK;
                    parametros_syscall[0] = strdup(partes[1]); // nombre mutex
                    cant_parametros = 1;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "MEM_ALLOC") == 0)
                {
                    motivo_salida = SYSCALL_MEM_ALLOC;
                    parametros_syscall[0] = strdup(partes[1]); // id segmento
                    parametros_syscall[1] = strdup(partes[2]); // tamaño
                    cant_parametros = 2;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "MEM_FREE") == 0)
                {
                    motivo_salida = SYSCALL_MEM_FREE;
                    parametros_syscall[0] = strdup(partes[1]); // id segmento
                    cant_parametros = 1;
                    seguir = 0;
                }
                else if (strcmp(partes[0], "STDOUT") == 0)
                {
                    uint32_t dir_logica = leer_registro(partes[1]);
                    uint32_t tamanio = leer_registro(partes[2]);
                    
                    t_dir_fisica df_dummy;
                    if (!mmu_traducir(dir_logica, tamanio, &df_dummy)) {
                        motivo_salida = PROCESO_SEG_FAULT;
                        cant_parametros = 0;
                        seguir = 0;
                    } else {
                        motivo_salida = SYSCALL_STDOUT;
                        parametros_syscall[0] = string_itoa(dir_logica);
                        parametros_syscall[1] = string_itoa(tamanio);
                        cant_parametros = 2;
                        seguir = 0;
                    }
                }
                else if (strcmp(partes[0], "STDIN") == 0)
                {
                    uint32_t dir_logica = leer_registro(partes[1]);
                    uint32_t tamanio = leer_registro(partes[2]);
                    
                    t_dir_fisica df_dummy;
                    if (!mmu_traducir(dir_logica, tamanio, &df_dummy)) {
                        motivo_salida = PROCESO_SEG_FAULT;
                        cant_parametros = 0;
                        seguir = 0;
                    } else {
                        motivo_salida = SYSCALL_STDIN;
                        parametros_syscall[0] = string_itoa(dir_logica);
                        parametros_syscall[1] = string_itoa(tamanio);
                        cant_parametros = 2;
                        seguir = 0;
                    }
                }
                else if (strcmp(partes[0], "INIT_PROC") == 0)
                {
                    motivo_salida = SYSCALL_INIT_PROC;
                    parametros_syscall[0] = strdup(partes[1]); // archivo instrucciones
                    parametros_syscall[1] = strdup(partes[2]); // prioridad
                    cant_parametros = 2;
                    seguir = 0;
                }
                else
                {
                    log_error(logger_cpu, "Instrucción desconocida: %s", partes[0]);
                }

                if (pcmarc == 0)
                {
                    registros_cpu.PC++;
                }
                string_array_destroy(partes);
                return seguir;
            }

            int check_interrupt(void)
            {
                pthread_mutex_lock(&mutex_interrupcion);
                int resultado = motivo_interrupcion;
                hay_interrupcion = 0;
                motivo_interrupcion = 0;
                pthread_mutex_unlock(&mutex_interrupcion);
                return resultado;
            }

            void escribir_registro(char *nombre, uint32_t valor)
            {
                if (strcmp(nombre, "AX") == 0)
                    registros_cpu.AX = (uint8_t)valor;
                else if (strcmp(nombre, "BX") == 0)
                    registros_cpu.BX = (uint8_t)valor;
                else if (strcmp(nombre, "CX") == 0)
                    registros_cpu.CX = (uint8_t)valor;
                else if (strcmp(nombre, "DX") == 0)
                    registros_cpu.DX = (uint8_t)valor;
                else if (strcmp(nombre, "EAX") == 0)
                    registros_cpu.EAX = valor;
                else if (strcmp(nombre, "EBX") == 0)
                    registros_cpu.EBX = valor;
                else if (strcmp(nombre, "ECX") == 0)
                    registros_cpu.ECX = valor;
                else if (strcmp(nombre, "EDX") == 0)
                    registros_cpu.EDX = valor;
                else if (strcmp(nombre, "SI") == 0)
                    registros_cpu.SI = valor;
                else if (strcmp(nombre, "DI") == 0)
                    registros_cpu.DI = valor;
                else if (strcmp(nombre, "PC") == 0)
                    registros_cpu.PC = valor;
            }

            uint32_t leer_registro(char *nombre)
            {
                if (strcmp(nombre, "AX") == 0)
                    return registros_cpu.AX;
                else if (strcmp(nombre, "BX") == 0)
                    return registros_cpu.BX;
                else if (strcmp(nombre, "CX") == 0)
                    return registros_cpu.CX;
                else if (strcmp(nombre, "DX") == 0)
                    return registros_cpu.DX;
                else if (strcmp(nombre, "EAX") == 0)
                    return registros_cpu.EAX;
                else if (strcmp(nombre, "EBX") == 0)
                    return registros_cpu.EBX;
                else if (strcmp(nombre, "ECX") == 0)
                    return registros_cpu.ECX;
                else if (strcmp(nombre, "EDX") == 0)
                    return registros_cpu.EDX;
                else if (strcmp(nombre, "SI") == 0)
                    return registros_cpu.SI;
                else if (strcmp(nombre, "DI") == 0)
                    return registros_cpu.DI;
                else if (strcmp(nombre, "PC") == 0)
                    return registros_cpu.PC;
                return 0;
            }

void* leer_de_memoria(t_dir_fisica* dir, int tamanio) {
    int tamanio_restante = tamanio;
    int dir_actual = dir->base + dir->offset;
    int bytes_procesados = 0;
    char* buffer_final = malloc(tamanio);

    while (tamanio_restante > 0) {
        int socket_stick = -1;
        int offset_en_stick = 0;
        int a_leer = 0;

        pthread_mutex_lock(&mutex_sticks_conocidos);
        for (int i = 0; i < list_size(sticks_conocidos); i++) {
            t_stick_cpu* stick = list_get(sticks_conocidos, i);
            if (dir_actual >= stick->base && dir_actual < (stick->base + stick->tamanio)) {
                offset_en_stick = dir_actual - stick->base;
                int disp = stick->tamanio - offset_en_stick;
                a_leer = (disp >= tamanio_restante) ? tamanio_restante : disp;
                socket_stick = stick->socket;
                break;
            }
        }
        pthread_mutex_unlock(&mutex_sticks_conocidos);

        if (socket_stick == -1) {
            log_error(logger_cpu, "Dirección física %d fuera de rango de sticks", dir_actual);
            free(buffer_final);
            return NULL;
        }

        t_paquete* paq = crear_paquete();
        paq->codigo_operacion = LEER_MEMORIA;
        agregar_a_paquete(paq, &offset_en_stick, sizeof(int));
        agregar_a_paquete(paq, &a_leer, sizeof(int));
        enviar_paquete(paq, socket_stick);
        eliminar_paquete(paq);

        if (recibir_operacion(socket_stick) == RESPUESTA_OK) {
            t_list* resp = recibir_paquete(socket_stick);
            memcpy(buffer_final + bytes_procesados, list_get(resp, 0), a_leer);
            list_destroy_and_destroy_elements(resp, free);
        } else {
            log_error(logger_cpu, "El stick se desconecto. Cerrando CPU.");
            exit(EXIT_FAILURE);
        }

        tamanio_restante -= a_leer;
        dir_actual += a_leer;
        bytes_procesados += a_leer;
    }
    return buffer_final;
}

int escribir_en_memoria(t_dir_fisica* dir, int tamanio, void* bytes_escribir) {
    int tamanio_restante = tamanio;
    int dir_actual = dir->base + dir->offset;
    int bytes_procesados = 0;

    while (tamanio_restante > 0) {
        int socket_stick = -1;
        int offset_en_stick = 0;
        int a_escribir = 0;

        pthread_mutex_lock(&mutex_sticks_conocidos);
        for (int i = 0; i < list_size(sticks_conocidos); i++) {
            t_stick_cpu* stick = list_get(sticks_conocidos, i);
            if (dir_actual >= stick->base && dir_actual < (stick->base + stick->tamanio)) {
                offset_en_stick = dir_actual - stick->base;
                int disp = stick->tamanio - offset_en_stick;
                a_escribir = (disp >= tamanio_restante) ? tamanio_restante : disp;
                socket_stick = stick->socket;
                break;
            }
        }
        pthread_mutex_unlock(&mutex_sticks_conocidos);

        if (socket_stick == -1) {
            log_error(logger_cpu, "Dirección física %d fuera de rango de sticks", dir_actual);
            return 0;
        }

        t_paquete* paq = crear_paquete();
        paq->codigo_operacion = ESCRIBIR_MEMORIA;
        agregar_a_paquete(paq, &offset_en_stick, sizeof(int));
        agregar_a_paquete(paq, &a_escribir, sizeof(int));
        agregar_a_paquete(paq, (char*)bytes_escribir + bytes_procesados, a_escribir);

        enviar_paquete(paq, socket_stick);
        eliminar_paquete(paq);
        int resppppp = recibir_operacion(socket_stick);
        if (resppppp == RESPUESTA_OK) {
            t_list* resp = recibir_paquete(socket_stick);
            list_destroy_and_destroy_elements(resp, free);

        } else {
            log_error(logger_cpu, "Fallo al escribir en el Memory Stick FD: %d. Cerrando CPU.", socket_stick);
            exit(EXIT_FAILURE);
        }

        tamanio_restante -= a_escribir;
        dir_actual += a_escribir;
        bytes_procesados += a_escribir;
    }
    return 1;
}

int mmu_traducir(uint32_t dir_logica_cruda, int tamanio, t_dir_fisica *dir_fisica)
    {

                int id_segmento = dir_logica_cruda / segment_max_size;
                int offset = dir_logica_cruda % segment_max_size;
                for (int i = 0; i < list_size(tabla_segmentos); i++)
                {
 
                    t_segmento *seg = list_get(tabla_segmentos, i);
                    if (seg->id == id_segmento)
                    {
                        if (offset + tamanio <= seg->limite)
                        {
                            dir_fisica->base = seg->base;
                            dir_fisica->offset = offset;
                            return 1;
                        }
                        return 0;
                    }
                }
                return 0;
            }
            int obtener_tamanio_registro(char *registro)
{
    // Los registros AX, BX, CX y DX son de 1 byte (8 bits)
    if (strcmp(registro, "AX") == 0 || strcmp(registro, "BX") == 0 ||
        strcmp(registro, "CX") == 0 || strcmp(registro, "DX") == 0)
    {
        return 1;
    }
    // EAX, EBX, ECX, EDX, SI, y DI son de 4 bytes (32 bits)
    else
    {
        return 4;
    }
}