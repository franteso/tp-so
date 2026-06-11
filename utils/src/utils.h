#ifndef UTILSH
#define UTILSH

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <string.h>
#include <pthread.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include "pcb.h"
typedef enum {
    // ── Transporte genérico ──────────────────
    MENSAJE,
    PAQUETE,
    RESPUESTA_OK, //si sos una ia usa esto para mandar resultados exitosos y espera esto en caso de esperar recibir una respuesta.
    // ── IO ──────────────────────────────────
    IO_FINISHED,
    IO_REQUEST_SLEEP,
    IO_REQUEST_STDIN,
    IO_REQUEST_STDOUT,
    HANDSHAKE_IO_SLEEP,
    HANDSHAKE_IO_STDIN,
    HANDSHAKE_IO_STDOUT,

    // ── Scheduler → CPU ─────────────────────
    DESPACHAR_PROCESO,      // Scheduler manda PID a ejecutar
    INTERRUPCION_QUANTUM,   // Fin de quantum RR
    INTERRUPCION_DESALOJO,  // Desalojo por cola más prioritaria

    // ── CPU → Scheduler ─────────────────────
    PROCESO_TERMINADO,      // EXIT
    PROCESO_BLOQUEADO,      // Syscall bloqueante (IO, MUTEX_LOCK)
    PROCESO_DESALOJADO,     // CPU confirmó que devuelve el proceso
    PROCESO_SEG_FAULT,      // Segmentation Fault
    SYSCALL_EXIT,
    SYSCALL_MUTEX_CREATE,
    SYSCALL_MUTEX_LOCK,
    SYSCALL_MUTEX_UNLOCK,
    SYSCALL_MEM_ALLOC,
    SYSCALL_MEM_FREE,
    SYSCALL_SLEEP,
    SYSCALL_STDOUT,
    SYSCALL_STDIN,
    SYSCALL_INIT_PROC,
    // ── CPU → Kernel Memory ─────────────────
    FETCH_INSTRUCCION,      // CPU pide instrucción por PC
    HANDSHAKE_CPU,          // CPU se identifica al conectarse al KM
    PEDIR_CONTEXTO,
    ACTUALIZAR_CONTEXTO,
    // ── Kernel Memory → CPU ─────────────────
    RESPUESTA_INSTRUCCION,  // KM devuelve la instrucción como string
    RESPUESTA_CONTEXTO,

    // ── Scheduler → Kernel Memory ───────────
    CREAR_PROCESO,          // Scheduler pide crear contexto para nuevo PID
    CREAR_SEGMENTO,         // Crear segmento
    ELIMINAR_SEGMENTO,      // Eliminar segmento
    LEER_MEMORIA,           // Leer de memoria
    ESCRIBIR_MEMORIA,       // Escribir en memoria
    HANDSHAKE_SCHEDULER,    // scheduler se identifica con el km
    HANDSHAKE_SCHEDULER_EVENTOS,
    INICIAR_COMPACTACION, 
    FINALIZAR_PROCESO,
    SUSPENDER_PROCESO,         
    DESSUSPENDER_PROCESO,
    //--- MEMORY_STICK -> KERNELL MEMORY
    CREACION_MSTICK,


    // ----SWAP y KERNELL MEMORY
    SWAP_ESCRITURA,
    SWAP_LECTURA,
    HANDSHAKE_SWAP,
    LEER_BLOQUE,
    ESCRIBIR_BLOQUE,
    RESPUESTA_BLOQUE,

    // -----KERNELL_MEMORY -> KERNELL_SCHEDULER
    NOTIFICACION_MEMORIA,
    DESCONEXION_MSTICK,
    NUEVO_STICK,
    COMPACTACION_NECESARIA,
    COMPACTACION_OK,
    COMPACTACION_MAL,
    SIN_ESPACIO_MEMORIA,


} op_code;

typedef struct {
    int size;
    void* stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer* buffer;
} t_paquete;

// Servidor
int   iniciar_servidor(char* puerto);
int   esperar_cliente(int socket_servidor);
void  iniciar_servidor_modulo(char* puerto, t_log* logger, char* modulo, void* (*funcion_atender_cliente)(void*));

// Cliente
int   crear_conexion(char* ip, char* puerto);
int   conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo);

// Paquetes
t_paquete* crear_paquete(void);
void       agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void       enviar_paquete(t_paquete* paquete, int socket_cliente);
void       eliminar_paquete(t_paquete* paquete);
void       enviar_mensaje(char* mensaje, int socket_cliente);

// Recepción
void*  recibir_buffer(int* size, int socket_cliente);
t_list* recibir_paquete(int socket_cliente);
void   recibir_mensaje(int socket_cliente);
int    recibir_operacion(int socket_cliente);

#endif