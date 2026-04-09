#include <utils/utils.h>

int main(int argc, char* argv[]) 
{

    printf("¡iniciando servidor!\n");
    int servidor = iniciar_servidor("8001");
    printf("¡esperando cliente!\n");
    int cliente = esperar_cliente(servidor);
    if (cliente >= 0) printf("¡Alguien se conectó!\n");


}
