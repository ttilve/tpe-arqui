# Manual de usuario

## Como correrlo

```
./compile.sh && docker exec tps chown -R $(id -u):$(id -g) /root/tpe
./run.sh
```

- run.sh activa el sonido del PC speaker: CoreAudio en Mac, PulseAudio en Linux/WSL.
- Si QEMU no arranca por el audio: `NOAUDIO=1 ./run.sh` (corre sin sonido).

## Comandos

Al arrancar aparece el prompt `$> `. `help` lista todos los comandos.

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
