#ifndef MEDIANO_PLAZO_H_
#define MEDIANO_PLAZO_H_

#include <stdint.h>
#include <pthread.h>
#include <commons/collections/dictionary.h>

typedef struct {
    uint32_t pid_a_vigilar;
    uint32_t id_bloqueo;
} t_args_suspension;

typedef struct {
    char* texto;
    uint32_t dir_fisica;
} t_stdin_pendiente;

typedef struct {
    uint32_t pid_a_vigilar;
    char* nombre_mutex;
    uint32_t id_bloqueo;
} t_args_suspension_mutex;

extern t_dictionary* stdin_pendientes;
extern pthread_mutex_t mutex_stdin_pendientes;

void* cronometro_suspension(void* arg);
void* cronometro_suspension_mutex(void* arg);
void revisar_y_des_suspender_procesos();

#endif