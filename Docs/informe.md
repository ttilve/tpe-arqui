# Informe TPE - Arquitectura de Computadoras

## Integrantes

- Thomas Tilve
- Lucas Baigorria
- Juan Ignacio Albarracin

## Diseño

### Estructura

```
Kernel/
  drivers/         video, consola, teclado, rtc, sonido
  interrupciones/  idt, handlers en asm, irq dispatcher, timer, excepciones,
                   registros (F1), syscalls
  asm/             inb, outb, cpuid
  include/         headers del kernel (la fuente esta en modernDos.h)

Userland/SampleCodeModule/
  asm/             wrappers de syscalls, exceptions.asm, rdtsc.asm
  libc/            stdio, string
  shell/           shell y comandos
  snake/           juego
  cracker/         fuerza bruta (cracker.c) y version -O2 (crackFast.c)
  include/         headers del userland
```

Userland nunca incluye headers de Kernel. Toda comunicacion pasa por int 80h.

### Syscalls

Ver `Docs/syscalls.md`.

- read no bloquea, para que el juego no se congele esperando teclas. La espera la hace getChar en la libc.
- No hay syscall de pixel individual: cada int 80h tiene un costo y dibujar pixel por pixel desde userland seria muy lento. Se dibuja con rectangulos.
- get_time devuelve UTC. La conversion a hora local la hace la shell.

### Video

Pure64 pone el modo grafico VESA antes de pasar a modo largo. Prueba, en orden, 1024x768 de
24 bits, 1024x768 de 32, 1366x768 de 32 y 1024x600 de 32, y usa el primero que soporte la placa.
Los datos del modo (ancho, alto, bits por pixel, pitch y direccion del framebuffer) quedan en
0x5C00 y los lee `videoDriver.c`.

El framebuffer es memoria lineal: escribir ahi es pintar la pantalla.

- `putPixel`: offset = x * (bpp / 8) + y * pitch. Escribe azul, verde y rojo (un byte cada uno).
  Usa bpp y pitch del modo, asi funciona con 24 y 32 bits.
- `drawRect`: rellena un rectangulo con putPixel.
- `drawChar`: fuente bitmap de 8x15 (`modernDos.h`), un byte por fila, un bit por pixel. Cada
  bit prendido se dibuja como un cuadrado de `scale x scale`: asi se agranda la letra.

`console.c` arma una terminal encima del driver:

- Cursor en pixeles. Al llegar al borde derecho baja de linea.
- Si la linea nueva no entra abajo, hace scroll: copia el framebuffer una linea hacia arriba
  (memcpy) y borra la ultima.
- Backspace retrocede el cursor y borra la letra.
- Cambiar la escala (syscall 6, comando zoom) limpia la pantalla: el texto viejo quedaria con
  otro tamano de grilla.

Pros:

- Simple: todo sale de putPixel.
- No depende de la resolucion: ancho, alto y pitch se leen del modo.

Contras:

- putPixel recalcula el offset en cada pixel: dibujar rectangulos grandes es lento.
- El scroll copia toda la pantalla.
- Si la placa no soporta ninguno de los modos de la lista, no hay video.

### Teclado

- Buffer circular de caracteres: lo consume read (shell).
- Array de estado pressed[128]: make code pone 1, break code (+0x80) pone 0. Lo consulta key_state (snake, 2 jugadores a la vez).

### Excepciones

Se manejan la 0 (division por cero) y la 6 (codigo de operacion invalido). Sus filas de la IDT
apuntan a `_exception0Handler` y `_exception6Handler` (`Kernel/interrupciones/interrupciones.asm`).

Los dos handlers salen de una macro: la IDT necesita una direccion distinta por excepcion. Los dos hacen estos pasos:

1. pushState: guarda los 15 registros de uso general. Arriba quedan RIP, CS, RFLAGS, RSP y SS,
   que apilo la CPU.
2. rdi = numero de excepcion, rsi = rsp (donde quedaron los registros).
3. Llama a `exceptionDispatcher` (`exceptions.c`). Es uno solo para las dos excepciones: lo que
   cambia es el numero que recibe en rdi (0 o 6), que usa para elegir el mensaje de error.

El struct `stackRegisters_t` tiene los campos en el mismo orden que la pila, asi C lee los
registros directamente desde ahi.

**Volver a la shell.** La instruccion iretq salta al RIP guardado en la pila, que es el de la instruccion que
fallo: si se vuelve ahi, falla otra vez y queda en un loop. Por eso, antes de terminar, el
dispatcher cambia en la pila RIP = 0x400000 (donde empieza el userland) y RSP = la base del
stack (una pila nueva). Despues el handler hace popState + iretq y la shell arranca de cero.
Como la shell arranca de cero, se pierde lo que habia en pantalla antes del error.

Antes de volver espera una tecla: la shell borra la pantalla al arrancar y sin la espera no se
llega a leer el error. Durante la excepcion las interrupciones estan apagadas (IF = 0), asi que
se espera con `_hlt` (sti + hlt) para que el teclado pueda avisar.

**Comandos de prueba.** div0 e invop estan en asm (`Userland/SampleCodeModule/asm/exceptions.asm`).
En C, el compilador cambio la division por comparaciones y la excepcion nunca salto: dividir por
cero en C es comportamiento indefinido. En asm, `div` y `ud2` se ejecutan si o si.

### Registros con F1

La consigna pide ver los registros "en cualquier momento". Como grupo, elegimos la tecla F1
(scancode 0x3B).

- Al apretar F1, la interrupcion del teclado (IRQ1) ya tiene los registros en la pila gracias a
  pushState. irqHandlerMaster pasa rsp en rsi y `keyboard_handler` llama a `saveRegisters`, que
  los copia a una variable `snapshot` del kernel (`registers.c`).
- El comando `inforeg` los pide con la syscall 11 (get_registers). Devuelve -1 si nunca se apreto F1.
- Se guarda solo al apretar (no al soltar): el teclado manda dos interrupciones por tecla.

Por que una copia: cuando se escribe `inforeg`, los registros son los de la shell ejecutando el
comando. La copia conserva los del instante elegido.

Hay dos structs: `stackRegisters_t` (orden de la pila) y `registers_t` (lo que recibe el userland).
`registers_t` esta repetido en `Userland/include/syscalls.h` porque el userland no incluye headers
del kernel. Los dos tienen que coincidir campo por campo.

## Aspectos tecnicos

### Sonido

El PC speaker se maneja con el PIT (8253/8254) y el puerto 61h. El PIT tiene 3 contadores
("canales") alimentados por un reloj de 1193180 Hz. El canal 0 es el timer (IRQ0, ~18.2 Hz)
y el canal 2 esta cableado al parlante.

Para sonar a `freq` Hz (`Kernel/drivers/sound.c`):

1. Puerto 43h <- 0xB6: canal 2, byte bajo y despues alto, modo 3 (onda cuadrada).
2. Puerto 42h <- divisor = 1193180 / freq (byte bajo y despues alto).
3. Puerto 61h: se prenden los bits 0 (habilita el canal 2) y 1 (conecta su salida al
   parlante). Se lee, se cambian solo esos bits y se escribe: el resto no es nuestro.

Apagar es limpiar esos dos bits. El divisor es de 16 bits: por eso freq >= 20 Hz.

beep (syscall 10) no bloquea. Prende el parlante, guarda el tick en el que hay que apagarlo
y vuelve. En cada IRQ0, `timer_handler` llama a `sound_tick`, que lo apaga cuando se cumple
el tiempo. Asi el snake puede hacer un beep al comer sin frenar el juego.

Pros:

- El que llama no espera: sirve dentro del loop del juego.
- No hace falta otro timer: se reusa la IRQ0.

Contras:

- La duracion tiene precision de un tick (~55 ms). Se redondea para arriba.
- Un solo sonido a la vez: un beep nuevo reemplaza al anterior.
- En hardware real puede no haber PC speaker conectado. No falla, pero no suena.
- En QEMU el audio depende del sistema: run.sh usa coreaudio en Mac, pa en Linux/WSL,
  y `NOAUDIO=1` para correr sin sonido.

### Snake

Codigo en `Userland/SampleCodeModule/snake/snake.c`. Usa solo syscalls: draw_rect,
draw_text, key_state, get_ticks, sleep y beep.

**Syscall 14 draw_text.** El puntaje y los menus van en posiciones fijas y con otra escala.
write no sirve: escribe en el cursor de la consola y puede hacer scroll. Dibujar la letra
desde userland obligaria a copiar la fuente del kernel y hacer una syscall por cada
cuadradito. draw_text usa la fuente del kernel y dibuja un string entero en una sola int 80h.
El fondo es transparente: para cambiar un numero primero se borra con draw_rect.

**Entrada.** read da caracteres: no tiene flechas ni dos teclas a la vez. key_state consulta el
array `pressed[128]` del driver de teclado: cada tick se lee el estado de las teclas de los dos
jugadores. Contra: el driver ignora el prefijo 0xE0, asi que el 8 del teclado numerico tambien
mueve hacia arriba.

**Loop.** `sys_sleep(1)` duerme hasta el proximo tick (hlt). Las teclas se leen en cada tick y la
vibora avanza cada 3 ticks (~6 pasos por segundo). La direccion pedida se guarda en `nextDir` y
se aplica en el paso siguiente: alcanza con apretar la tecla un tick, no hace falta acertarle
al momento del paso.

**Cuerpo: buffer circular.** `body[MAX_LEN]` con indice `head` y largo `len`. Avanzar es
`head = (head + 1) % MAX_LEN`; la cola esta en `head - len + 1`. Mover la vibora es O(1):
no se corren los elementos del array.

**Choques: matriz de ocupacion.** `occupied[ROWS][COLS]` tiene 1 donde hay vibora. Saber si la
cabeza choca es O(1) en vez de recorrer los cuerpos (O(largo)). Cuesta 1200 bytes y hay que
mantenerla al dia cuando avanza la cabeza y se libera la cola.

**Comida.** Generador congruencial lineal con semilla en los ticks al abrir el juego. Se elige
al azar la k-esima celda libre: siempre termina, aunque la grilla este casi llena.

**Paso en fases.** Con dos jugadores, mover uno y despues el otro le da ventaja al primero.
`step()` hace:

1. Calcula las cabezas nuevas de todos (la computadora elige su direccion aca).
2. Libera la cola de los que no comen: se puede entrar donde habia una cola.
3. Chequea todos los choques, incluido cabeza contra cabeza.
4. Si murio uno gana el otro; si murieron los dos, empate. Si no, mueve a todos.

**Jugador de la computadora (greedy).** Mira solo el paso siguiente. Entre las direcciones que
no la matan elige, en orden: no entrar en una celda sin vecinos libres, acercarse a la comida
(distancia Manhattan) y, a igual distancia, la celda con mas vecinos libres.

- Pro: O(1) por paso y facil de explicar.
- Contra: no ve encierros grandes. Puede meterse en una zona cerrada por su propio cuerpo y
  quedar sin salida.

**Redibujo incremental.** Cada paso cambia pocas celdas por vibora: la cabeza nueva, la vieja
(pasa a color de cuerpo) y la cola que se borra. Solo esas se dibujan, mas la comida y el
puntaje. Redibujar la grilla entera serian 1200 rectangulos por paso y se veria el parpadeo.
Contra: si algo se dibuja mal queda en pantalla hasta la proxima partida.

**Sonidos.** Al comer, un beep de 60 ms que no frena el juego. Al terminar, una melodia: ahi si
se espera entre nota y nota porque la partida ya termino.

**Cambio de pantalla.** Entre el menu y el juego se espera a que se suelte ESC (`waitRelease`),
si no la pantalla siguiente lo veria apretado. Al salir se vacia el buffer del teclado para
que las letras WASD no aparezcan en la shell.

Contras generales:

- La velocidad es fija.
- El timer usa 18 ticks por segundo y el real es 18.2: los tiempos tienen ~1% de error.

## Agregados

Cosas que no pide el enunciado y agregamos:

- Comando `args`: muestra como se separa la linea en argumentos. Sirvio para probar el parseo.
- Comando `beep [freq] [ms]`: prueba el driver de sonido desde la shell.
- `time` muestra la hora argentina (UTC-3) y corrige la fecha al cruzar la medianoche.
- stderr se muestra en rojo (syscall write con fd 2).
- Syscall 14 `draw_text`: texto en cualquier posicion y escala (puntaje y menus del snake).
- Snake: menu, revancha con ENTER, empate (choque simultaneo o cabeza contra cabeza),
  grilla llena, melodias al ganar y al perder.
- `run.sh` elige el audio segun el sistema (CoreAudio en Mac, PulseAudio en Linux) y
  `NOAUDIO=1` corre sin sonido.
- `compile.sh`: compila en el contenedor de Docker con un solo comando.

## Kernel Cracker: optimizaciones

Codigo en `Userland/SampleCodeModule/cracker/`. `sethash` guarda el hash objetivo en el kernel
(syscall 12). `crack` prueba las claves de 5 letras de `aaaaa` a `zzzzz` con 5 for anidados
desde 'a', y en cada intento pide el hash al kernel por int 80h (syscall 13), como pide el
enunciado.

**Medicion con rdtsc.** rdtsc devuelve los ciclos de CPU desde que arranco la maquina (edx:eax).
Para pasar a segundos hace falta saber cuantos ciclos hay por segundo: se cuentan durante 18
ticks del timer y se corrige porque el timer da 18.2 por segundo. Despues,
segundos = ciclos / ciclos por segundo. rdtsc se ejecuta en userland: es una instruccion de la
CPU, no un dispositivo, y llamarla por syscall le sumaria el costo de la syscall a la medicion.

**Versiones.** `crack N` corre la version N, asi se puede comparar en vivo:

1. **Hash entero.** Calcula la funcion de la catedra completa para cada palabra: 5 pasos de
   `h * 33 + c` por intento.
2. **Hash por prefijos.** Cada for calcula el hash de su prefijo una sola vez y se lo pasa al de
   adentro. Ademas, de `????a` a `????b` el hash sube exactamente 1: el for de adentro solo
   suma 1. Queda 1 suma por intento en vez de 5 multiplicaciones.
3. **Camino corto de get_hash.** `_syscallHandler` compara rax con 13 al entrar: si es get_hash
   devuelve `targetHash` en rax y hace iretq, sin pushState, sin popState y sin pasar por C.
   Solo toca rax, asi que sigue respetando que las syscalls preservan los demas registros.
   Para poder comparar, la syscall 15 devuelve lo mismo pero por el camino normal: la usan las
   versiones 1 y 2.
4. **Optimizacion del compilador.** El userland se compila sin optimizar (-O0). La version 4 es
   el mismo codigo que la 3 en `crackFast.c`, con `#pragma GCC optimize ("O2")`: las variables
   quedan en registros en vez de la pila. La llamada a get_hash no se puede sacar del for porque
   esta en asm y el compilador no sabe que devuelve.

Tiempos para el peor caso (`zzzzz`, 11.881.376 intentos), en QEMU sin aceleracion:

| Version | Cambio | Tiempo (s) | Mejora vs. anterior |
|---------|--------|------------|---------------------|
| 1 | hash entero, get_hash por C | 6.984 | - |
| 2 | hash por prefijos | 6.100 | 13% |
| 3 | camino corto de get_hash en asm | 5.273 | 14% |
| 4 | compilado con -O2 | 5.048 | 4% |

El tiempo que queda es casi todo el de la int 80h: entrar y salir de la interrupcion cuesta mucho
mas que el hash. En QEMU sin aceleracion las interrupciones se emulan y pesan todavia mas; en una
PC real las diferencias entre versiones deberian ser mayores.

Pros:

- La V2 y la V3 no cambian el resultado ni la cantidad de syscalls: solo bajan el costo de cada una.
- El camino corto no cambia la interfaz: el userland llama a get_hash igual que antes.

Contras:

- El camino corto es un caso especial en el handler: cada syscall paga una comparacion mas.
- La syscall 15 existe solo para medir.
- La V4 repite el codigo de la V3 en otro archivo para poder compilarlo distinto.

## Codigo de terceros

| Que | De donde |
|-----|----------|
| x64BareBones (incluye Pure64 y el packer de modulos) | https://github.com/alejoaquili/x64BareBones |
