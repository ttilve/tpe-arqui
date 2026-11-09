#include <stdint.h>
#include <timer.h>
#include <keyboard.h>
#include <registers.h>

// Ahora esta funcion recibe tambien un parametro regs: que marca el tope de la pila con los registros guardados (lo pasa interrupciones.asm en rsi)
void irqDispatcher(uint64_t irq, stackRegisters_t * regs) {
	switch (irq) {
		case 0:
			timer_handler();
			break;
        case 1:
	        keyboard_handler(regs);
	        break;
	}
}