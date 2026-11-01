#include <stdint.h>
#include <timer.h>
#include <keyboard.h>

void irqDispatcher(uint64_t irq) {
	switch (irq) {
		case 0:
			timer_handler();
			break;
        case 1:
	        keyboard_handler();
	        break;
	}
}