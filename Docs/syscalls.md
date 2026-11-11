# syscalls

Se llaman con int 80h. Convencion de Linux x86-64:

- rax: numero de syscall
- rdi, rsi, rdx, r10, r8: argumentos 1 a 5 (como maximo 5; r9 no se usa como argumento,
  porque el handler lo usa para pasarle el numero de syscall al dispatcher en C)
- rax: valor de retorno (negativo = error)

El kernel preserva todos los registros menos rax.
Un numero de syscall que no existe devuelve -1.

fd: 0 = stdin (teclado), 1 = stdout (pantalla), 2 = stderr (pantalla, rojo)

| #  | Nombre        | Argumentos                    | Retorno            |
|----|---------------|-------------------------------|--------------------|
| 0  | read          | fd, buf, count                | caracteres leidos  |
| 1  | write         | fd, buf, count                | caracteres escritos|
| 2  | get_time      | rtc_time_t *t                 | 0 / -1             |
| 3  | get_ticks     | -                             | ticks              |
| 4  | sleep         | ms                            | 0                  |
| 5  | clear_screen  | -                             | 0                  |
| 6  | set_font_size | scale                         | 0 / -1             |
| 7  | draw_rect     | x, y, width, height, color    | 0 / -1             |
| 8  | screen_info   | screen_t *s                   | 0 / -1             |
| 9  | key_state     | scancode                      | 1 apretada / 0     |
| 10 | beep          | freq, ms                      | 0 / -1             |
| 11 | get_registers | registers_t *r                | 0 / -1 sin snapshot|
| 12 | set_hash      | hash                          | 0                  |
| 13 | get_hash      | -                             | hash               |
| 14 | draw_text     | x, y, str, color, scale       | chars / -1         |
| 15 | get_hash_slow | -                             | hash               |
| 16 | rdtsc         | -                             | ciclos de CPU      |

Notas:
- Las syscalls que reciben un puntero (read, write, get_time, screen_info, get_registers,
  draw_text) devuelven -1 si el puntero es nulo. La IDT esta en la direccion 0: escribir ahi
  la romperia.
- read no bloquea: si no hay teclas devuelve 0. getChar de la libc es el que espera.
- sleep(ms) duerme la CPU (hlt) hasta que pasen ms milisegundos, redondeado para arriba a
  ticks de ~55 ms. sleep(0) es un caso especial: duerme solo hasta la proxima interrupcion
  (una tecla o el timer). Lo usa getChar para esperar sin ocupar la CPU.
- get_ticks cuenta las interrupciones del timer: 18.2 por segundo (TICKS_PER_SECOND = 18).
- set_font_size acepta scale de 1 a 4 (-1 si no) y limpia la pantalla.
- read y write devuelven -1 si el fd no es valido (read solo acepta 0; write, 1 y 2).
- draw_rect devuelve -1 si (x, y) queda fuera de la pantalla. Si el rectangulo se pasa del
  borde, dibuja solo la parte que entra.
- get_time devuelve UTC.
- beep no bloquea: prende el parlante y vuelve enseguida; el timer lo apaga despues de ms
  (precision de un tick, ~55 ms). Un beep nuevo reemplaza al anterior. freq 0 o ms 0 apaga el
  sonido. freq valida: 20 a 20000 Hz.
- color en formato 0xRRGGBB.
- get_hash (13) tiene un camino corto en `_syscallHandler`: devuelve el hash en rax y hace
  iretq sin guardar registros ni pasar por C (la llama el cracker en cada intento).
  get_hash_slow (15) devuelve lo mismo por el camino normal: solo sirve para medir la diferencia.
- rdtsc (16) devuelve el contador de ciclos de la CPU (Time Stamp Counter). El cracker lo usa
  para medir el tiempo: userland no ejecuta la instruccion rdtsc, se la pide al kernel.
- draw_text: cada caracter ocupa 8x15 pixeles por scale (1 a 4). Fondo transparente.
  Devuelve -1 si scale es invalida o el texto no entra a lo alto; si no entra a lo ancho,
  dibuja los caracteres que entran.

```c
typedef struct {
    uint8_t seconds, minutes, hours, day, month;
    uint16_t year;
} rtc_time_t;

typedef struct {
    uint32_t width, height;
} screen_t;

typedef struct {
    uint64_t rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp;
    uint64_t r8, r9, r10, r11, r12, r13, r14, r15;
    uint64_t rip, rflags;
} registers_t;
```