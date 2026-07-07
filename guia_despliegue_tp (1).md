# Guía de Despliegue del TP — De cero a módulos corriendo

Guía personal armada a partir de la práctica real, para repasar antes de cada entrega. Cubre desde que prendés la VM hasta que tenés los módulos comunicándose entre sí en varias máquinas.

---

## 0. Qué vas a necesitar antes de arrancar

- VirtualBox con la(s) VM Server ya instalada(s).
- PuTTY instalado en Windows.
- Usuario de GitHub y acceso al repo del TP (`sisoputnfrba/tp-...`) y al repo de las commons (`sisoputnfrba/so-commons-library`).
- 5 minutos para generar un Personal Access Token de GitHub (lo hacemos en el paso 3).

---

## 1. Prender la VM y conseguir la IP

No podés conectarte por SSH sin saber la IP, y para saber la IP hay que entrar primero directo desde VirtualBox (sin PuTTY).

1. Abrí VirtualBox y arrancá la VM. Se abre una ventana con una consola de texto (aunque no tenga interfaz gráfica).
2. Logueate ahí mismo con el usuario/contraseña de la VM.
3. Corré:
   ```bash
   ip addr
   ```
   o si no existe ese comando:
   ```bash
   ifconfig
   ```
4. Buscá la interfaz que **no** sea `lo` (esa es localhost). Vas a ver algo como:
   ```
   2: enp0s3: <BROADCAST,MULTICAST,UP,LOWER_UP> ...
       inet 192.168.0.180/24 ...
   ```
5. Anotá esa IP (ej: `192.168.0.180`). La vas a necesitar para PuTTY.

> Si vas a levantar varias VMs (ver paso 8), repetí esto en cada una y anotá todas las IPs antes de seguir.

---

## 2. Conectarte por PuTTY

1. Abrí **PuTTY** en Windows.
2. En "Host Name (or IP address)" poné la IP que anotaste (ej: `192.168.0.180`).
3. Puerto: **22** (reservado para SSH, no usar para otra cosa).
4. Click en **Open**.
5. Logueate con `login as:` y la contraseña de la VM.

### Problema común: "Access denied" al loguear
- Confirmá que la contraseña es la correcta (revisar el material de la cátedra si son credenciales default).
- PuTTY no muestra ningún carácter al tipear la password (ni asteriscos), es normal — no significa que no se esté escribiendo.
- Cuidado con el layout de teclado si la contraseña tiene símbolos (`@`, `_`, `-`), puede tipear otro carácter del esperado.

### Problema común: no puedo copiar/pegar en la ventana de PuTTY
Esto pasa seguido y tiene solución rápida:

1. **Primero probá `Shift + Insert`** para pegar (en vez de click derecho). Es el método más confiable.
2. Si el click derecho tampoco pega nada, revisá la configuración de la sesión:
   - Click derecho en la **barra de título** de PuTTY → **Change Settings...**
   - Menú izquierdo: **Window → Selection**
   - En "Action of mouse buttons" seleccioná **Windows** (no `xterm`).
   - Aplicar.
3. Confirmá también que el texto esté realmente copiado en Windows: seleccionalo de nuevo con el mouse (arrastrando), muchas veces con solo seleccionarlo ya queda en el portapapeles.
4. Si nada funciona, como último recurso se puede tipear a mano (lento, pero funciona).

---

## 3. Generar el Personal Access Token (PAT) de GitHub

1. En el navegador (Windows), entrá a GitHub → click en tu foto de perfil → **Settings**.
2. Menú izquierdo, al final: **Developer settings**.
3. **Personal access tokens → Tokens (classic)**.
4. **Generate new token (classic)** — el botón verde arriba a la derecha de la lista (no entres a editar un token existente, ese solo muestra configuración, no el valor).
5. Completá:
   - **Note**: algo descriptivo, ej. `tp-so-entrega`.
   - **Expiration**: corta (1 día), es buena práctica de seguridad.
   - **Scopes**: tildar **`repo`** (acceso completo a repos, incluidos privados).
6. **Generate token** al final de la página.
7. Te aparece una pantalla **nueva** con el token completo en verde (empieza con `ghp_...`) y un botón de copiar al lado.
8. **Copiá ese valor inmediatamente** y guardalo en un lugar temporal (notepad). Si salís de esa pantalla o la recargás, el valor no se puede volver a ver — hay que generar uno nuevo.

### Si el repo pertenece a una organización (ej: `sisoputnfrba`)
Puede requerir autorización SSO además del scope `repo`:
- En la lista de tokens classic, fijate si aparece un botón **"Configure SSO" / "Enable SSO"** al lado del token.
- Si aparece, hacé click y **Authorize** sobre la organización correspondiente.
- Si no aparece esa opción, significa que la organización no tiene SSO configurado — no hace falta este paso.

### Cómo verificar que el token funciona (antes de pelearte con git)
Una vez en la VM (PuTTY), probá:
```bash
curl -u TU_USUARIO:TU_TOKEN https://api.github.com/user
```
Si te devuelve un JSON con tu perfil de GitHub, el token está bien. Si dice `Bad credentials`, el token está mal copiado o expirado.

---

## 4. Clonar el repo del TP

### Método recomendado: token directo en la URL (evita el prompt oculto de password)
El prompt de password de PuTTY no muestra nada de lo que se pega/tipea, lo que genera errores difíciles de detectar. Para evitar eso, se mete el token directo en el comando:

```bash
git clone https://TU_USUARIO:TU_TOKEN@github.com/sisoputnfrba/tp-2026-1c-NombreDeTuGrupo.git
```

Ejemplo real:
```bash
git clone https://franteso:ghp_xxxxxxxxxxxxxxxxxxxx@github.com/sisoputnfrba/tp-2026-1c-Losgagas.git
```

Como es un comando normal (no un prompt oculto), ves exactamente lo que estás tipeando/pegando, así evitás el problema de tokens "cortados" o mal pegados.

### Método alternativo: clone normal con prompts
```bash
git clone https://github.com/sisoputnfrba/tp-2026-1c-NombreDeTuGrupo.git
```
- `Username for 'https://github.com':` → tu usuario de GitHub.
- `Password for 'https://usuario@github.com':` → pegar el token (con Shift+Insert). Ojo: si esto falla o tira `Invalid username or token`, usar el método de la URL directa de arriba.

### Verificar que clonó bien
```bash
ls
cd tp-2026-1c-NombreDeTuGrupo
ls
cat README.md
```

### Error: "Invalid username or token. Password authentication is not supported"
Causas posibles, en orden de probabilidad:
1. Token mal copiado (cortado, con espacio de más). Volver a copiar con cuidado.
2. Token expirado. Generar uno nuevo (paso 3).
3. Falta autorización SSO con la organización (ver paso 3).
4. Falta el scope `repo` tildado en el token.

Diagnóstico rápido: probar el `curl` del paso 3. Si el curl funciona pero el `git clone` no, el problema es específicamente cómo se está pasando la password en el prompt de git — usar el método de la URL directa.

---

## 5. Clonar e instalar la librería de Commons

Es normal que la VM no tenga esto instalado de entrada, incluso si "ya la habías instalado" en otra VM (cada VM es independiente).

### Verificar si ya está instalada
```bash
ldconfig -p | grep commons
```
Si no devuelve nada, no está instalada.

### Instalarla
```bash
git clone https://github.com/sisoputnfrba/so-commons-library.git
cd so-commons-library
make install
```
Si falla por permisos:
```bash
sudo make install
```

### Actualizar el linker después de instalar
```bash
sudo ldconfig
```

### Volver a compilar tu TP
```bash
cd ~/tp-2026-1c-NombreDeTuGrupo
make
```

### Errores comunes al compilar
| Síntoma | Causa probable | Solución |
|---|---|---|
| `cannot find -lcommons` | Commons no instaladas o `ldconfig` no corrido | Repetir instalación + `sudo ldconfig` |
| `fatal error: commons/...h: No such file` | Header no encontrado | Verificar que `make install` de commons terminó sin error |
| `undefined reference to...` | Problema de linkeo en el Makefile del TP | Revisar que el Makefile del proyecto linkee bien contra `-lcommons` |

---

## 6. Editar archivos de configuración: nano vs vim

Para este tipo de configs (pocos parámetros, cambios simples de IP/puerto), **nano alcanza de sobra**. No hace falta vim salvo que ya lo manejes cómodo por costumbre — vim tiene más curva de aprendizaje y no aporta nada extra para este caso de uso.

### Usar nano
```bash
nano config.txt
```
- Editás directo con las flechas y el teclado, como cualquier editor simple.
- Guardar: `Ctrl + O` (la letra O), Enter para confirmar el nombre.
- Salir: `Ctrl + X`.

Si no está instalado:
```bash
sudo apt install nano
```

### Alternativa rápida sin abrir editor: `sed`
Útil para reemplazar un valor puntual en uno o varios archivos de una sola vez (podés meterlo en un script de bash para automatizar, como sugiere la cátedra):
```bash
sed -i 's/localhost/192.168.0.180/' config.txt
```

### Verificar el resultado
```bash
cat config.txt
```

---

## 7. Configurar IP y puertos correctamente

### Regla de oro
**Nunca** usar `localhost` hardcodeado en el código ni en los configs si vas a distribuir en varias VMs. Es el error más común que hace que "en local funcione pero en la entrega no".

### Caso A: todos los módulos en una sola VM (varias ventanas PuTTY, misma IP)
- **IP**: la misma para todos los módulos (la IP única de la VM).
- **Puertos**: cada módulo que escucha conexiones (hace `bind`) necesita un puerto **distinto** de los demás, sino chocan con error `Address already in use`.

| Módulo | IP en su config | Puerto |
|---|---|---|
| Servidor A (escucha) | — | 8000 |
| Cliente que se conecta a A | IP de la VM | 8000 |
| Servidor B (escucha) | — | 8001 |
| Cliente que se conecta a B | IP de la VM | 8001 |

### Caso B: módulos distribuidos en varias VMs
- **IP**: cada módulo apunta a la IP real de la VM donde corre el módulo con el que se conecta (no todos la misma).
- **Puertos**: no es obligatorio que sean distintos entre VMs distintas (cada máquina tiene su propio espacio de puertos), pero sí conviene mantener > 1024 para evitar puertos reservados del sistema.

### Verificar conectividad entre VMs (antes de levantar los módulos)
```bash
ping 192.168.0.181
```
Si responde, la red está bien configurada entre las VMs.

---

## 8. Simular varias VMs distintas (para practicar el escenario distribuido real)

1. Con la VM original **apagada**, en VirtualBox: click derecho sobre ella → **Clone**.
2. Ponerle un nombre distinto (ej: `VM-Server-2`).
3. **Tildar "Reinitialize the MAC address of all network cards"** — importante para que no choquen en la red.
4. Elegir **Full clone**.
5. Repetir para la cantidad de VMs necesarias.
6. Revisar que todas usen el **mismo tipo de adaptador de red** (Host-only, Bridged, etc. — el que hayas usado en el TP0). Se configura en Settings de la VM → Network.
7. Prender cada VM, entrar directo desde VirtualBox y anotar su IP (`ip addr`), como en el paso 1.
8. Abrir una ventana de PuTTY por cada VM, cada una con su IP correspondiente.
9. En cada VM: repetir clone del repo (mismo token si no expiró) + instalar commons + compilar + configurar el módulo correspondiente con las IPs reales de las otras VMs.

---

## 9. Levantar los módulos y verificar que todo funciona

1. En cada ventana de PuTTY (una por módulo), correr el ejecutable correspondiente según indique el README del TP.
2. Revisar los **logs** de cada módulo: deberían mostrar que las conexiones se establecieron y que la secuencia de eventos esperada ocurrió. Sin logs suficientes no hay forma de confirmar que la prueba salió bien.
3. Si hay demasiado log irrelevante, usar los niveles de logueo de la librería de commons (info, debug, warning, error) en vez de comentar/descomentar `printf` a mano.
4. Verificar con `htop` que no queden esperas activas (procesos consumiendo 100% de CPU sin hacer nada útil) ni indicios de memory leaks.

### Multiplexores de terminal (opcional, para manejar varios módulos desde una sola ventana)
Si preferís no abrir tantas ventanas de PuTTY y manejar todo desde una sola conexión:
```bash
tmux
```
(instalar si falta: `sudo apt install tmux`)

Atajos básicos:
- `Ctrl+B` luego `C` → nueva pestaña
- `Ctrl+B` luego `N` / `P` → siguiente / anterior pestaña
- `Ctrl+B` luego `%` → dividir verticalmente
- `Ctrl+B` luego `"` → dividir horizontalmente
- `Ctrl+B` luego flechas → moverse entre paneles

---

## 10. Checklist final de errores comunes (repaso rápido)

| Error | Causa | Solución |
|---|---|---|
| Módulos conectan en local pero no en la entrega | `localhost` hardcodeado | Usar `getaddrinfo` y la IP real, nunca `localhost` |
| Comportamiento no determinístico solo en la entrega | Un solo CPU en local vs. varios en las VMs reales, condiciones de carrera | Probar con Helgrind, usar semáforos correctamente |
| Hay que esperar ~30s al bajar el servidor para reconectar | Puerto queda en estado de espera por seguridad de Linux | `setsockopt` con opción de reusar IP/puerto, o revisar con `lsof` |
| No compila | Faltan Makefiles subidos o falta instalar la shared library | Revisar el paso 5 de esta guía |
| No se sabe si la prueba anduvo | Pocos logs | Agregar logs en puntos clave del flujo |
| Muchos logs irrelevantes | Exceso de `printf` debugging | Usar niveles de logueo de la librería de commons |

---

## 11. Al terminar de practicar (o después de la entrega real)

- Revocar cualquier token de prueba que hayas usado (Settings → Developer settings → Personal access tokens → Delete).
- Borrar el repo clonado de la VM si no es tuya (labo compartido).
- Cerrar sesiones abiertas (PuTTY, GitHub en el navegador) y llevarte todo lo que trajiste al laboratorio.
