#include "operaciones_cpu.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include "cpu_gestor.h"

void ejecutar_proceso_en_cpu (int socket_kernel, int socket_memoria){

}


void solicitar_contexto_a_memoria (int pid, int socket_memoria){

    //Creamos, llenamos, mandamos y borramos el paquete
    t_paquete* paquete =crear_paquete();
    paquete->codigo_operacion = OBTENER_CONTEXTO;
    agregar_a_paquete (paquete, &pid, sizeof(int));
    enviar_paquete (paquete, socket_memoria);
    eliminar_paquete(paquete);

    //Recibimos la respuesta de la memoria
    int cod_op = recibir_operacion(socket_memoria);
    if (cod_op != RESPUESTA_CONTEXTO){
        return NULL;
    }
    t_list* valores = recibir_paquete (socket_memoria);
    t_contexto_ejecucion* contexto = malloc(sizeof(t_contexto_ejecucion));

    contexto -> pid = *(int*)list_get(valores,0);
    void* reg_aux = list_get(valores, 1);
    memcpy(&(contexto->registros), reg_aux, sizeof(t_registro));
    contexto->tabla_segmentos = (t_list*)list_get(valores,2);
    list_destroy(valores);
    return contexto;
}