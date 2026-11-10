# Manual de usuario

## Como correrlo

```
./compile.sh && docker exec tps chown -R $(id -u):$(id -g) /root/tpe
./run.sh
```

- run.sh activa el sonido del PC speaker: CoreAudio en Mac, PulseAudio en Linux/WSL.
- Si QEMU no arranca por el audio: `NOAUDIO=1 ./run.sh` (corre sin sonido).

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
| `crack [1-4]` | busca la clave del hash |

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
- Despues pide apretar una tecla cualquiera y vuelve a la shell.

### invop

Provoca un codigo de operacion invalido para probar la excepcion 6.

- Muestra el error en rojo ("Error: codigo de operacion invalido") y luego todos los registros en el momento del error (incluido el RIP).
- Despues pide apretar una tecla cualquiera y vuelve a la shell.

### F1 e inforeg

Sirven para ver los registros del procesador en cualquier momento.

- El F1 sirve para guardar todos los registros del momento en el que se presiona la tecla. Funciona en cualquier momento: escribiendo en la shell, jugando al snake o durante una excepcion.
- El comando `inforeg` muestra los ultimos registros guardados con la tecla F1.
- Si todavia no se apreto F1, `inforeg` avisa en rojo: "No hay registros guardados: apreta F1 primero".

Ejemplo:

```
(apretar F1)
$> inforeg
```
### sethash <hash>

Carga en el kernel el hash que despues busca `crack` (syscall 12).

- Acepta decimal o hexadecimal con `0x`.
- Sin argumento, o con un numero invalido, muestra el uso.

### gethash

Muestra el hash cargado (syscall 13). Arranca en 0.

### crack [1-4]

Busca por fuerza bruta la clave de 5 letras minusculas (de `aaaaa` a `zzzzz`) cuyo hash
es el cargado con `sethash`. Al terminar muestra la clave y el tiempo en segundos.

- Primero calibra el reloj durante 1 segundo ("Calibrando el reloj...").
- Sin argumento usa la version 4, la mas rapida. Las versiones 1 a 3 sirven para comparar
  (ver la tabla del informe).
- Si ninguna clave de 5 letras da ese hash, lo avisa en rojo.
- El peor caso es `zzzzz` (11.881.376 intentos): unos 5 a 7 segundos en QEMU.

```
$> sethash 0x3110e3ab07
Hash cargado: 0x3110e3ab07
$> crack
Calibrando el reloj...
Buscando con la version 4...
Clave: zzzzz
Tiempo: 5.048 segundos (14172583890 ciclos)
```
