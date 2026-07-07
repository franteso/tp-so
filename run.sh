#!/bin/bash

# ==========================================
# CONFIGURACIÓN DE PARÁMETROS
# ==========================================
# Script que va a ejecutar el scheduler de arranque
SCRIPT_INICIAL="MEMORIA_PRE_0.prc"

# Cada elemento del array levanta una instancia con ese argumento:
# Tipos de IO (Levanta 3 IOs: uno SLEEP, uno STDIN, uno STDOUT)
TIPOS_IO=("SLEEP" "STDIN" "STDOUT")

# Tamaños de los Memory Sticks (Levanta 2 sticks, uno de 64 y otro de 128)
TAMANIOS_STICK=("64")

# IDs de las CPUs (Levanta 2 CPUs, con ID 1 y 2)
IDS_CPU=("1")


# ==========================================
# FUNCIÓN PARA LEVANTAR TERMINALES
# ==========================================
abrir_terminal() {
    local modulo=$1
    local args=$2
    echo "Levantando $modulo $args..."
    
    if command -v x-terminal-emulator > /dev/null; then
        x-terminal-emulator -T "$modulo $args" -e "bash -c 'cd $modulo && ./bin/$modulo $args; exec bash'" &
    elif command -v gnome-terminal > /dev/null; then
        gnome-terminal --title="$modulo $args" -- bash -c "cd $modulo && ./bin/$modulo $args; exec bash" &
    else
        xterm -title "$modulo $args" -e "bash -c 'cd $modulo && ./bin/$modulo $args; exec bash'" &
    fi
}

echo "🚀 Iniciando módulos del TP..."

# 1. Kernel Memory (Solo config)
abrir_terminal "kernel_memory" "memory.config"
sleep 1.5

# 2. Swap (Solo config)
abrir_terminal "swap" "swap.config"
sleep 1.5

# 3. Kernel Scheduler (Config + Script Inicial)
abrir_terminal "kernel_scheduler" "scheduler.config $SCRIPT_INICIAL"
sleep 1.5

# 4. Memory Sticks (Config + Tamaño)
for tamanio in "${TAMANIOS_STICK[@]}"; do
    abrir_terminal "memory_stick" "memory_stick.config $tamanio"
    sleep 0.5
done

# 5. IOs (Config + Tipo)
for tipo in "${TIPOS_IO[@]}"; do
    abrir_terminal "io" "io.config $tipo"
    sleep 0.5
done

# 6. CPUs (Config + ID)
for id in "${IDS_CPU[@]}"; do
    abrir_terminal "cpu" "cpu.config $id"
    sleep 0.5
done

echo "✅ ¡Todos los módulos enviados a correr con sus argumentos!"
