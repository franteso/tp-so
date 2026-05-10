#ifndef LISTENER_H_
#define LISTENER_H_

// Función que corre en un hilo aparte, escucha todo lo que manda el scheduler
void* listen_scheduler(void* socket_kernel);

#endif
