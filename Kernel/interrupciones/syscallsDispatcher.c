#include <stdint.h>
#include <syscalls.h>
#include <console.h>
#include <videoDriver.h>
#include <keyboard.h>
#include <timer.h>
#include <rtc.h>
#include <sound.h>
#include <interrupciones.h>
#include <registers.h>
#include <lib.h>

#define STDIN  0
#define STDOUT 1
#define STDERR 2

#define COLOR_STDOUT 0x00FFFFFF
#define COLOR_STDERR 0x00FF4040

#define NULL ((void *) 0)

uint64_t targetHash = 0;    // Quitamos el static: la lee interrupciones.asm (camino corto de get_hash)

//lee hasta count caracteres del buffer del teclado
static int64_t sys_read(uint64_t fd, char * buf, uint64_t count) {
	if (fd != STDIN || buf == NULL)
		return -1;
	uint64_t i = 0;
	char c;
	while (i < count && (c = keyboard_getChar()) != 0)
		buf[i++] = c;
	return i;
}

static int64_t sys_write(uint64_t fd, const char * buf, uint64_t count) {
	uint32_t color;
	if (buf == NULL)
		return -1;
	if (fd == STDOUT)
		color = COLOR_STDOUT;
	else if (fd == STDERR)
		color = COLOR_STDERR;
	else
		return -1;
	for (uint64_t i = 0; i < count; i++)
		consolePutChar(buf[i], color);
	return count;
}

// sleep(0) no espera un tick: duerme la CPU solo hasta la proxima interrupcion (una tecla o el timer)
static int64_t sys_sleep(uint64_t ms) {
	if (ms == 0) {
		_hlt();
		return 0;
	}
	uint64_t ticksToWait = (ms * TICKS_PER_SECOND + 999) / 1000; //redondea para arriba
	uint64_t start = ticks_elapsed();
	while (ticks_elapsed() - start < ticksToWait)
		_hlt();
	return 0;
}

// recorta el rectangulo a la pantalla para no escribir fuera del framebuffer
static int64_t sys_draw_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t color) {
	uint64_t sw = getScreenWidth();
	uint64_t sh = getScreenHeight();
	if (x >= sw || y >= sh)
		return -1;
	if (x + w > sw) w = sw - x;
	if (y + h > sh) h = sh - y;
	drawRect(color, x, y, w, h);
	return 0;
}

// dibuja str en (x, y) con la fuente del kernel; corta los caracteres que no entran
static int64_t sys_draw_text(uint64_t x, uint64_t y, const char * str, uint64_t color, uint64_t scale) {
	if (str == NULL || scale < 1 || scale > 4)
		return -1;
	uint64_t cw = getCharWidth() * scale;
	uint64_t ch = getCharHeight() * scale;
	if (y + ch > getScreenHeight())
		return -1;
	uint64_t i = 0;
	while (str[i] != 0 && x + cw <= getScreenWidth()) {
		drawChar(str[i], color, x, y, scale);
		x += cw;
		i++;
	}
	return i;
}

static int64_t sys_screen_info(screen_t * s) {
	if (s == NULL)
		return -1;
	s->width = getScreenWidth();
	s->height = getScreenHeight();
	return 0;
}

uint64_t syscallDispatcher(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t id) {
	switch (id) {
		case 0:  return sys_read(a1, (char *) a2, a3);
		case 1:  return sys_write(a1, (const char *) a2, a3);
		case 2:
			if (a1 == 0)              // un puntero nulo pisaria la IDT (esta en la direccion 0)
				return -1;
			rtc_getTime((rtc_time_t *) a1);
			return 0;
		case 3:  return ticks_elapsed();
		case 4:  return sys_sleep(a1);
		case 5:  consoleClear(); return 0;
		case 6:
			if (a1 < 1 || a1 > 4)
				return -1;
			consoleSetScale(a1);
			return 0;
		case 7:  return sys_draw_rect(a1, a2, a3, a4, a5);
		case 8:  return sys_screen_info((screen_t *) a1);
		case 9:  return keyboard_isPressed(a1);
		case 10: return sound_beep(a1, a2);
		case 11:                      // get_registers
			if (a1 == 0)
				return -1;
			return getRegisters((registers_t *) a1);
		case 12: targetHash = a1; return 0;
		case 13: return targetHash;
		case 14: return sys_draw_text(a1, a2, (const char *) a3, a4, a5);
		case 15: return targetHash;   // get_hash por el camino normal (solo para medir la V3)
		case 16: return readTsc();    // ciclos de CPU desde el arranque (para medir tiempos)
		default: return -1;           // syscall inexistente
	}
}