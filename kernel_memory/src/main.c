#include <utils/utils.h>
#include "memory_gestor.h"


t_log* memory_logger;
t_config* memory_config;
char* PUERTO_ESCUCHA;
int TAM_MEMORIA;
int TAM_PAGINA;
int RETARDO_RESPUESTA;

void inicializar_gestor() {
    memory_config = config_create("memory.config");
    if (memory_config == NULL) {
        printf("Error: No se encontró memory.config\n");
        abort();
    }

    PUERTO_ESCUCHA = config_get_string_value(memory_config, "PUERTO_ESCUCHA");
    TAM_MEMORIA = config_get_int_value(memory_config, "TAM_MEMORIA");
    TAM_PAGINA = config_get_int_value(memory_config, "TAM_PAGINA");
    RETARDO_RESPUESTA = config_get_int_value(memory_config, "RETARDO_RESPUESTA");

    memory_logger = log_create("memory.log", "MEMORY", 1, LOG_LEVEL_INFO);
}


int main(int argc, char* argv[]) 
{
    inicializar_gestor();

    printf("¡iniciando servidor!\n");
    int servidor = iniciar_servidor(PUERTO_ESCUCHA);
    printf("¡esperando cliente!\n");
    int cliente = esperar_cliente(servidor);
    if (cliente >= 0) printf("¡Alguien se conectó!\n");


}
