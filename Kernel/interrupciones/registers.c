#include <registers.h>

// La tecla que vamos a usar para tomar una foto del estado de los registros va a ser F1

static registers_t snapshot;        // Aca quiero guardar una copia de los registros en el momento que se apreto F1 (F1 la elegimos nosotros)
static int hasSnapshot = 0;         // Variable = 0 significa que todavia no se apreto F1

// A esta funcion la llama el teclado al apretar F1: copia los registros de la pila en 'snapshot', que no va a cambiar hasta el proximo F1
void saveRegisters(stackRegisters_t * regs) {
	snapshot.rax = regs->rax;
	snapshot.rbx = regs->rbx;
	snapshot.rcx = regs->rcx;
	snapshot.rdx = regs->rdx;
	snapshot.rsi = regs->rsi;
	snapshot.rdi = regs->rdi;
	snapshot.rbp = regs->rbp;
	snapshot.rsp = regs->rsp;
	snapshot.r8  = regs->r8;
	snapshot.r9  = regs->r9;
	snapshot.r10 = regs->r10;
	snapshot.r11 = regs->r11;
	snapshot.r12 = regs->r12;
	snapshot.r13 = regs->r13;
	snapshot.r14 = regs->r14;
	snapshot.r15 = regs->r15;
	snapshot.rip = regs->rip;
	snapshot.rflags = regs->rflags;
	hasSnapshot = 1;
}

// La llama la syscall 11: copia el snapshot a donde pidio el userland.
// Devuelve -1 si todavia no hay snapshot.
int64_t getRegisters(registers_t * out) {
	if (!hasSnapshot)
		return -1;
	*out = snapshot;   // Copio el struct entero de una
	return 0;
}