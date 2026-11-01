#include <timer.h>

static uint64_t ticks = 0;

void timer_handler(void) {
	ticks++;
}

uint64_t ticks_elapsed(void) {
	return ticks;
}

uint64_t seconds_elapsed(void) {
	return ticks / 18;
}