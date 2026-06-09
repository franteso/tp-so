#ifndef MEDIANO_PLAZO_H_
#define MEDIANO_PLAZO_H_

#include <stdint.h>


typedef struct {
    uint32_t pid_a_vigilar;
} t_args_suspension;

// Firma de la función que va a ejecutar el hilo
void* cronometro_suspension(void* arg);

#endif