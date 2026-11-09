#include <timer.h>
#include <sound.h>

static uint64_t ticks = 0;

void timer_handler(void) {
	ticks++;
	sound_tick();   // apaga el beep cuando se cumple su duracion
}

uint64_t ticks_elapsed(void) {
	return ticks;
}

uint64_t seconds_elapsed(void) {
	return ticks / 18;
}