definir los opcode para que se puedan comunicar los modulos
2. Definir el PCB en el Kernel Scheduler
El Scheduler no puede planificar nada sin el PCB. Es el struct central.
3. Kernel Memory mock
Es el más simple: solo devuelve instrucciones y responde OK. Desbloquea el desarrollo de la CPU.
4. CPU — ciclo de instrucción
Depende del mock de Kernel Memory para el fetch.
5. Kernel Scheduler — planificación
Va último porque depende de que la CPU ya pueda ejecutar instrucciones.
