#ifndef MEDIANO_PLAZO_H_
#define MEDIANO_PLAZO_H_

#include <stdint.h>


typedef struct {
    uint32_t pid_a_vigilar;
} t_args_suspension;

void* cronometro_suspension(void* arg);
void revisar_y_des_suspender_procesos();

#endif