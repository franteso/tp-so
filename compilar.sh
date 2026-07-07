#!/bin/bash

echo "🚀 Compilando UTN SO - tp-2026-1c-Losgagas..."

# Lista de módulos en orden de dependencia
MODULOS=("utils" "kernel_memory" "swap" "kernel_scheduler" "memory_stick" "io" "cpu")

for modulo in "${MODULOS[@]}"; do
    echo "-----------------------------------"
    echo "🛠️ Compilando $modulo..."
    # Hacemos clean y make. Si algo falla, el script se frena.
    make -C $modulo clean > /dev/null
    if make -C $modulo; then
        echo "✅ $modulo compilado exitosamente."
    else
        echo "❌ Error al compilar $modulo. Abortando."
        exit 1
    fi
done

echo "-----------------------------------"
echo "🎉 ¡Todo compilado correctamente!"
