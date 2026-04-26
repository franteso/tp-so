# Informe de Arquitectura y Feedback Inicial

¡Excelente trabajo hasta ahora! Tu código es muy claro y estructurado, y ya tenés listas las conexiones de red básicas y las operaciones principales del módulo **IO**, lo cual te ahorra muchísimo tiempo.

Sin embargo, tras analizar detalladamente todos los archivos, detecté varios puntos clave (especialmente relacionados con C y la gestión de memoria) que **deberíamos corregir** antes de meter mano a los algoritmos de planificación. Si no corregimos esto ahora, escalar a múltiples procesos va a ser un dolor de cabeza.

## User Review Required

> [!WARNING]
> **Peligro de Memory Leaks / Segfaults en IO**
> En `io/src/conexiones.c`, función `ejecutar_stdout`: haces un `printf` (o `log_info` con `%s`) de la variable `contenido` recibida del paquete. 
> *Riesgo*: Si el Kernel Scheduler te manda un string **sin** el caracter nulo al final (`\0`), el `log_info` va a seguir leyendo basura de la memoria hasta que explote por *segmentation fault*. Hay que asegurarse de que el Kernel *siempre* envíe el `\0` incluido en el `tamanio`, o modificar `ejecutar_stdout` para agregar el `\0` manualmente.

> [!IMPORTANT]
> **Problemas con variables globales en `kernel_scheduler`**
> En `scheduler_gestor.h` definiste `extern char* planification_algorithm;` pero en `scheduler.c` usaste `algoritmo_planificacion = config_get...` (nombres diferentes). Además, no estás inicializando el resto de las variables requeridas en el archivo de configuración (ej. `rr_quantum`, `queue_preemption`, etc.). Esto va a hacer que fallen en tiempo de ejecución.

## Proposed Changes

Antes de codear los algoritmos en sí (FIFO/RR), te propongo dejar estas bases sólidas para el Check 2:

### utils/src/

#### [NEW] `utils/src/pcb.h`
El PCB debe ser conocido por Kernel y CPU. Propongo crear este archivo compartido con las estructuras:
- `t_pcb`: Contendrá el PID, Program Counter, Estado, Registros (AX, BX, CX, DX) y el Quantum residual.
- `t_contexto`: Estructura para despachar a la CPU y que la CPU lo devuelva.

#### [MODIFY] `utils/src/utils.h`
Incluiremos las declaraciones de hilos y semáforos, y posiblemente las definiciones genéricas del PCB.

### kernel_scheduler/src/

#### [MODIFY] `kernel_scheduler/src/scheduler.c`
- Corregir los nombres de variables desalineados con `scheduler_gestor.h`.
- Cargar **todos** los valores del config (`rr_quantum`, `queues_algorithms`, etc.).

#### [NEW] `kernel_scheduler/src/colas.h` / `colas.c`
- Crear las colas principales del sistema: `NEW`, `READY`, `EXEC` (usualmente un puntero al PCB actual), `BLOCKED` (lista o diccionario) y `EXIT`.
- Definir **mutexes** para cada cola, ya que vamos a tener el "hilo principal" del Scheduler encolando procesos nuevos, y un "hilo despachador" que los manda a la CPU. La concurrencia sin mutex rompe las `t_list` y las `t_queue` de las commons.

## Verification Plan

### Automated Tests
1. **Compilación**: Revisar que el módulo `scheduler` compile sin advertencias (*warnings*) luego de corregir los desajustes de los archivos `.h` y `.c`.
2. **Memory Leaks**: Verificar mentalmente que todos los `list_destroy_and_destroy_elements` están en su lugar, especialmente en los paquetes del Kernel que todavía no hemos escrito.

### Manual Verification
- Validar las estructuras del PCB propuestas contra el documento "Plug & Pray.docx" para asegurarnos de que no falta ningún campo requerido (como el archivo de seudocódigo).

¿Estás de acuerdo con arrancar primero por arreglar las variables de configuración del Kernel, crear el `PCB`, y dejar las Colas (Listas Seguras con Mutex) preparadas?
