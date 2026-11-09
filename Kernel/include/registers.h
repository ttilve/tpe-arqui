#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>

// Registros guardados en la pila al entrar a una interrupcion o excepcion, en el mismo orden en que quedaron en memoria:
// Primero lo ultimo que apilo pushState (r15), al final lo que apilo la CPU
typedef struct {
	uint64_t r15, r14, r13, r12, r11, r10, r9, r8;   // apilados por pushState
	uint64_t rsi, rdi, rbp, rdx, rcx, rbx, rax;      // apilados por pushState
	uint64_t rip, cs, rflags, rsp, ss;               // apilados por la CPU
} stackRegisters_t;

// Formato que recibe el userland en la syscall 11 (get_registers)
// Tiene que ser IGUAL al registers_t de Userland/include/syscalls.h
typedef struct {
	uint64_t rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp;
	uint64_t r8, r9, r10, r11, r12, r13, r14, r15;
	uint64_t rip, rflags;
} registers_t;

void saveRegisters(stackRegisters_t * regs);
int64_t getRegisters(registers_t * out);


#endif