 #ifndef CONEXIONES_H_
 #define CONEXIONES_H_


// Inicia el servidor del Scheduler para escuchar a la CPU y a I/O
void* atender_cliente_scheduler(void* arg);
void inicializar_gestor(char* path_config);
#endif 

