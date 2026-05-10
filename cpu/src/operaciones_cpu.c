#include "cpu_gestor.h"
#include "utils.h"
#include "operaciones_cpu.h"


void ejecutar_proceso_en_cpu(int pid) {
    int seguir = 1;
    while (seguir) {
        char* instruccion = fetch_instruccion(pid, registros_cpu.PC);
        seguir = decode_execute(instruccion);
        free(instruccion);
        if (seguir && check_interrupt()) {
            seguir = 0;
        }
    }
    return motivo;
}

void inicializar_registros(int pid)
{
memset(&registros_cpu, 0, sizeof(t_registro));
}

char* fetch_instruccion(int pid, uint32_t pc)
{
    t_paquete* paquete = crear_paquete();
    paquete->codigo_operacion = FETCH_INSTRUCCION;
    agregar_a_paquete(paquete, &pid, sizeof(int));
    agregar_a_paquete(paquete, &pc, sizeof(uint32_t));
    enviar_paquete(paquete, socket_memoria);
    eliminar_paquete(paquete);
    list_destroy_and_destroy_elements(paquete, free);

    t_paquete* paquete_recibido = recibir_paquete(socket_memoria);
    char* instruccion=malloc(paquete_recibido->tamano_payload + 1);
    memcpy(instruccion, paquete_recibido->payload, paquete_recibido->tamano_payload);
    instruccion[paquete_recibido->tamano_payload] = '\0';
    eliminar_paquete(paquete_recibido);
    list_destroy_and_destroy_elements(paquete_recibido, free);
    return instruccion;
}

int   decode_execute(char *linea_instruccion)
{

}

int   check_interrupt(void)
{

}

void  devolver_proceso(int pid, int motivo)
{

}