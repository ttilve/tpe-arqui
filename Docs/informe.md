# Informe TPE - Arquitectura de Computadoras

## Integrantes

- Thomas Tilve
- Lucas Baigorria
- Juan Ignacion Albarracin

## Diseño

### Estructura

```
Kernel/
  drivers/     video, font, keyboard, time (timer + rtc), sound
  interrupts/  idt, irq dispatcher, exceptions, syscalls
  asm/         rutinas en asm (puertos, rdtsc, cpuid)
  include/     headers del kernel

Userland/SampleCodeModule/
  libc/        stdio, string, wrappers de syscalls en asm
  shell/       shell y comandos
  snake/
  cracker/
  include/     headers del userland
```

Userland nunca incluye headers de Kernel. Toda comunicacion pasa por int 80h.

### Syscalls

Ver `Docs/syscalls.md`.

- read no bloquea, para que el juego no se congele esperando teclas. La espera la hace getChar en la libc.
- No hay syscall de pixel individual: cada int 80h tiene un costo y dibujar pixel por pixel desde userland seria muy lento. Se dibuja con rectangulos.
- get_time devuelve UTC. La conversion a hora local la hace la shell.

### Teclado

- Buffer circular de caracteres: lo consume read (shell).
- Array de estado pressed[128]: make code pone 1, break code (+0x80) pone 0. Lo consulta key_state (snake, 2 jugadores a la vez).

### Snapshot de registros

Se toma al apretar F1 (scancode 0x3B). Se consulta con get_registers.

## Aspectos tecnicos

## Kernel Cracker: optimizaciones

| Version | Cambio | Tiempo (s) |
|---------|--------|------------|

## Codigo de terceros
| x64BareBones | https://github.com/alejoaquili/x64BareBones |