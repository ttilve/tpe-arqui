#include <stdint.h>
#include <timer.h>

void irqDispatcher(uint64_t irq) {
	switch (irq) {
		case 0:
			timer_handler();
			break;
	}
}