#ifndef CONEXIONES_H_
#define CONEXIONES_H_




void inicializar_gestor(char* config_path);
void ejecutar_sleep(int socket_kernel);
void ejecutar_stdout(int socket_kernel);
void ejecutar_stdin(int socket_kernel);

#endif /* CONEXIONES_H_ */