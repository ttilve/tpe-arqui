#include <stdint.h>
#include <console.h>
#include <keyboard.h>
#include <interrupciones.h>
#include <registers.h>

#define RED   0x00FF0000
#define WHITE 0x00FFFFFF

#define ZERO_DIVISION  0
#define INVALID_OPCODE 6

#define USERLAND_ADDRESS 0x400000 // Esto es donde yo quiero que arranque el userland (la shell)

// Esta en kernel.c y devuelve el comienzo de la pila del kernel
void * getStackBase();


// Imprime una linea tipo "RAX: 0x1234"
static void printRegister(const char * name, uint64_t value) {
	consolePrint(name, WHITE);
	consolePrint(": 0x", WHITE);
	consolePrintHex(value, WHITE);
	consoleNewline();
}

// La llama el handler en asm
// exception = rdi = que excepcion fue
// regs      = rsi = tope de la pila, donde empiezan los registros guardados
void exceptionDispatcher(uint64_t exception, stackRegisters_t * regs) {
	consoleNewline();
	if (exception == ZERO_DIVISION)
		consolePrint("Error: division por cero", RED);
	else if (exception == INVALID_OPCODE)
		consolePrint("Error: codigo de operacion invalido", RED);
	consoleNewline();

    // Registros guardados por pushState
	printRegister("RAX", regs->rax);
	printRegister("RBX", regs->rbx);
	printRegister("RCX", regs->rcx);
	printRegister("RDX", regs->rdx);
	printRegister("RSI", regs->rsi);
	printRegister("RDI", regs->rdi);
	printRegister("RBP", regs->rbp);
	printRegister("R8 ", regs->r8);
	printRegister("R9 ", regs->r9);
	printRegister("R10", regs->r10);
	printRegister("R11", regs->r11);
	printRegister("R12", regs->r12);
	printRegister("R13", regs->r13);
	printRegister("R14", regs->r14);
	printRegister("R15", regs->r15);

	// Registros guardados por la CPU al producirse la excepcion
	printRegister("RIP", regs->rip);
	printRegister("CS ", regs->cs);
	printRegister("RFLAGS", regs->rflags);
	printRegister("RSP", regs->rsp);
	printRegister("SS ", regs->ss);

	consolePrint("Presione ENTER para volver a la shell", RED);
	consoleNewline();
	// Vacio el buffer: lo que se tipeo antes del error no cuenta como respuesta
	while (keyboard_getChar() != 0)
		;
	// Durante la excepcion las interrupciones estan apagadas: las prendemos
	// para que el teclado funcione, y esperamos hasta que llegue un ENTER.
	while (keyboard_getChar() != '\n')
		_hlt();

	// Volver a la shell: cambiamos lo que iretq va a leer de la pila
	// RIP: en vez de volver a la instruccion que fallo, arranca la shell de cero
	// RSP: pila limpia, porque la del programa quedo a mitad de camino
	regs -> rip = USERLAND_ADDRESS;
	regs -> rsp = (uint64_t) getStackBase();

}

