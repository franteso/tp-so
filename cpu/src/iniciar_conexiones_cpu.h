#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include <commons/log.h>
// Las saque pq se puede hacer una funcion en utils, que hace lo mismo que estas tres
void inicializar_gestor(char* config_path);
// int conectar_a_memoria(void);
// int conectar_a_kernel(void);
// int conectar_a_memory_stick(void); // 👇 Nueva función
 
// int conectar_a_modulo(char* ip, char* puerto, t_log* logger, char* modulo); <-- Puesta en utils ya que varios modulos la utilizan, y ahorramos código en varias partes 

#endif /* CONEXIONES_H_ */