# Manual de usuario

## Como correrlo

### Requisitos

- Docker (para compilar) y QEMU (`qemu-system-x86_64`, para correr).
- Linux, WSL o Mac. Los comandos se corren desde la carpeta del repo.

### 1. Crear el contenedor (una sola vez)

Se compila dentro de un contenedor llamado `tps`, con la imagen de la catedra
`agodio/itba-so:2.0` y el repo montado en `/root/tpe`:

```
docker pull agodio/itba-so:2.0
docker run -d -v "$PWD":/root/tpe --name tps -it agodio/itba-so:2.0
```

- Si el contenedor ya existe, no hace falta crearlo de nuevo: `compile.sh` lo arranca.
- La imagen es para procesadores x86-64. En una Mac con procesador Apple (M1 o posterior) se
  agrega `--platform linux/amd64` despues de `docker run` y Docker la emula.

### 2. Compilar

```
./compile.sh && docker exec tps chown -R $(id -u):$(id -g) /root/tpe
```

- `compile.sh` hace `make clean` y `make all` dentro del contenedor. `make all` compila el
  Toolchain, el bootloader, el kernel y el userland, y arma la imagen.
- El contenedor compila como root: el `chown` devuelve los archivos a tu usuario para que
  QEMU pueda abrir la imagen.
- Resultado: `Image/x64BareBonesImage.img` (imagen booteable) y
  `Image/x64BareBonesImage.qcow2` (la que usa QEMU).

### 3. Correr en QEMU

```
./run.sh
```

- run.sh activa el sonido del PC speaker: CoreAudio en Mac, PulseAudio en Linux/WSL.
- Si QEMU no arranca por el audio: `NOAUDIO=1 ./run.sh` (corre sin sonido).

### 4. Grabar la imagen en un pendrive

Se graba `Image/x64BareBonesImage.img` en el pendrive entero (no en una particion).
Se borra todo lo que tenga el pendrive.

Linux (fuera de WSL; WSL no ve los pendrives):

```
lsblk                       # identificar el pendrive, por ejemplo /dev/sdb
sudo dd if=Image/x64BareBonesImage.img of=/dev/sdX bs=4M conv=fsync status=progress
```

Mac:

```
diskutil list               # identificar el pendrive, por ejemplo /dev/disk4
diskutil unmountDisk /dev/diskN
sudo dd if=Image/x64BareBonesImage.img of=/dev/rdiskN bs=4m
```

Windows: con Rufus (modo "Imagen DD") o balenaEtcher, eligiendo el archivo `.img`.

- Hay que asegurarse de que `/dev/sdX` o `/dev/diskN` sea el pendrive y no el disco de la
  computadora.
- Para bootear, elegir el pendrive en el menu de arranque del BIOS. Si la PC tiene UEFI,
  activar el modo Legacy/CSM.
- Si la placa de video no tiene ninguno de los modos VESA que pide Pure64, el kernel muestra
  en modo texto "Error: no hay un modo de video VESA disponible. Sistema detenido." y se frena.

## Comandos

Al arrancar aparece el prompt `$> `. Se escribe el comando y se aprieta ENTER.

- Los argumentos se separan con espacios. Maximo 8 palabras y 127 caracteres por linea.
- Backspace borra el ultimo caracter.
- Si el comando no existe, aparece en rojo "Comando desconocido: ...".
- Los errores se muestran en rojo.

| Comando | Para que sirve |
|---------|----------------|
| `help` | lista los comandos |
| `clear` | limpia la pantalla |
| `time` | fecha y hora |
| `zoom in` / `zoom out` | tamano del texto |
| `args` | muestra como se separan los argumentos |
| `div0` | provoca una division por cero |
| `invop` | provoca un codigo de operacion invalido |
| `inforeg` | registros guardados con F1 |
| `beep [freq] [ms]` | suena el PC speaker |
| `snake` | juego de la vibora |
| `sethash <hash>` | carga el hash a buscar |
| `gethash` | muestra el hash cargado |
| `crack [1-4] [N]` | busca la clave de N letras del hash |

### help

Lista todos los comandos con una descripcion corta.

### clear

Borra la pantalla y deja el prompt arriba.

### time

Muestra la fecha y la hora del sistema en hora argentina (UTC-3), con el formato
`dd/mm/aaaa hh:mm:ss`.

- El reloj de la PC (RTC) guarda la hora en UTC. El comando le resta 3 horas y, si cruza la
  medianoche, corrige el dia, el mes y el ano.

```
$> time
10/11/2026 21:30:05 (UTC-3)
```

### zoom in | zoom out

Agranda o achica el texto de la shell. Hay 4 tamanos (1 a 4); arranca en 1.

- Al cambiar el tamano se limpia la pantalla.
- Despues de una excepcion (div0, invop) la shell vuelve al tamano 1.
- En el tamano maximo, `zoom in` avisa "Ya esta en el tamano maximo". Lo mismo con `zoom out`
  en el minimo.
- Sin argumento, o con otro argumento, muestra el uso.

```
$> zoom in
$> zoom out
```

### args

Muestra como la shell separa la linea en argumentos. Sirve para probar el parseo.

```
$> args hola  mundo
argc = 3
argv[0] = [args]
argv[1] = [hola]
argv[2] = [mundo]
```

### beep [freq] [ms]

Hace sonar el PC speaker a `freq` Hz durante `ms` milisegundos.

- Sin argumentos: 440 Hz durante 200 ms.
- Con un argumento: cambia la frecuencia y deja 200 ms.
- Frecuencia valida: 20 a 20000 Hz. Fuera de ese rango muestra un error.
- No bloquea: el prompt vuelve enseguida mientras suena.
- La duracion tiene una precision de ~55 ms (un tick del timer).
- Un beep nuevo corta el anterior. `beep 0` apaga el sonido.

Ejemplos:

```
$> beep
$> beep 880
$> beep 262 1000
```

### snake

Abre el juego de la vibora. Primero muestra un menu:

| Tecla | Modo |
|-------|------|
| 1 | Un jugador |
| 2 | Dos jugadores (humano vs humano) |
| 3 | Contra la computadora |
| ESC | Volver a la shell |

Controles:

| Jugador | Teclas | Color |
|---------|--------|-------|
| Flechas | flechas del teclado | verde |
| WASD (modo 2) | W arriba, S abajo, A izquierda, D derecha | azul |
| CPU (modo 3) | la maneja la computadora | amarillo |

- ESC durante la partida: vuelve al menu.
- La vibora avanza sola (unos 6 pasos por segundo). No se puede girar 180 grados.
- Cada comida (cuadrado rojo) suma 1 punto y hace crecer la vibora una celda.
- El puntaje se ve arriba de la grilla: en 2 jugadores, cada uno de su lado.

Fin de la partida:

- Pierde la vibora que choca contra el borde, contra su propio cuerpo o contra la otra vibora.
- Se puede entrar en la celda que deja libre una cola en ese mismo paso.
- Si chocan las dos en el mismo paso, o cabeza contra cabeza: empate.
- Si se llena la grilla: con 1 jugador se gana; con 2 gana el de mas puntaje.
- Al terminar suena una melodia (subiendo si hay ganador, bajando si no).
- ENTER juega otra partida en el mismo modo. ESC vuelve al menu.

Sonidos: un beep corto al comer y una melodia al terminar.

### div0

Provoca una division por cero para probar la excepcion 0.

- Muestra el error en rojo ("Error: division por cero") y luego todos los registros en el momento del error (incluido el RIP).
- Despues pide apretar ENTER ("Presione ENTER para volver a la shell") y vuelve a la shell.
  Lo que se tipeo antes del error se descarta, y las otras teclas no hacen nada.

### invop

Provoca un codigo de operacion invalido para probar la excepcion 6.

- Muestra el error en rojo ("Error: codigo de operacion invalido") y luego todos los registros en el momento del error (incluido el RIP).
- Despues pide apretar ENTER y vuelve a la shell, igual que `div0`.

### F1 e inforeg

Sirven para ver los registros del procesador en cualquier momento.

- F1 guarda los registros que tenia el procesador justo cuando llego la interrupcion del
  teclado. Se puede apretar en cualquier momento: escribiendo en la shell, jugando al snake,
  durante `crack` o con el mensaje de una excepcion en pantalla.
- Lo que se guarda es lo que estaba ejecutando la CPU en ese instante, que no siempre es el
  programa que se ve:
  - En la shell esperando una tecla, o en el snake entre paso y paso, la CPU suele estar
    dormida dentro del kernel (en la syscall sleep). Entonces RIP es una direccion del kernel
    (0x10XXXX) y R9 tiene el numero de syscall (4). RCX y R10 tienen la direccion de userland
    a la que va a volver.
  - Durante `crack` la CPU esta trabajando en el userland: RIP es una direccion del userland
    (0x40XXXX).
  - Durante una excepcion, F1 guarda el estado del kernel esperando el ENTER, no el de la
    instruccion que fallo (esos registros ya se muestran en el mensaje de la excepcion).
- El comando `inforeg` muestra los ultimos registros guardados con la tecla F1, en hexadecimal.
- Si todavia no se apreto F1, `inforeg` avisa en rojo: "No hay registros guardados: apreta F1 primero".

Ejemplo:

```
(apretar F1)
$> inforeg
```

### sethash <hash>

Carga en el kernel el hash que despues busca `crack` (syscall 12).

- Acepta decimal o hexadecimal con `0x`, hasta 64 bits.
- Sin argumento muestra el uso.
- Con un numero invalido o que no entra en 64 bits avisa en rojo "Hash invalido".

### gethash

Muestra el hash cargado (syscall 13). Arranca en 0.

### crack [1-4] [N]

Busca por fuerza bruta la clave de N letras minusculas (con N = 5, de `aaaaa` a `zzzzz`)
cuyo hash es el cargado con `sethash`. Al terminar muestra la clave y el tiempo en segundos.

- El primer argumento es la version (1 a 4). Sin argumentos usa la version 4, la mas rapida.
  Las versiones 1 a 3 sirven para comparar (ver la tabla del informe).
- El segundo argumento es N, la cantidad de letras: de 1 a 6. Sin el usa 5, como el ejemplo
  del enunciado. Para pasar N hay que pasar tambien la version.
- Si N esta fuera de rango avisa en rojo "N tiene que estar entre 1 y 6". Con 6 letras son
  308.915.776 intentos: el peor caso (`zzzzzz`) tardo 134 segundos en QEMU con la version 4.
  Con 7 serian 26 veces mas (estimado: cerca de una hora).
- Primero calibra el reloj durante 1 segundo ("Calibrando el reloj...").
- Si ninguna clave de N letras da ese hash, lo avisa en rojo.
- Con N = 5 el peor caso es `zzzzz` (11.881.376 intentos): unos 5 a 7 segundos en QEMU.

```
$> sethash 0x3110e3ab07
Hash cargado: 0x3110E3AB07
$> crack
Calibrando el reloj...
Buscando con la version 4, claves de 5 letras...
Clave: zzzzz
Tiempo: 5.112 segundos (14369057334 ciclos)
$> sethash 0x17c97fd69
Hash cargado: 0x17C97FD69
$> crack 4 4
Calibrando el reloj...
Buscando con la version 4, claves de 4 letras...
Clave: hola
Tiempo: 0.060 segundos (170151180 ciclos)
```
