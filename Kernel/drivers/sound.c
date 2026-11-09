#include <sound.h>
#include <lib.h>
#include <timer.h>

#define PIT_FREQUENCY 1193180   // frecuencia base del PIT en Hz
#define PIT_CHANNEL2  0x42      // dato del canal 2 (el del parlante)
#define PIT_COMMAND   0x43      // registro de configuracion del PIT
#define SPEAKER_PORT  0x61

// 10 11 011 0: canal 2, byte bajo y despues alto, modo 3 (onda cuadrada), binario
#define CHANNEL2_SQUARE_WAVE 0xB6

// bit 0: habilita el canal 2, bit 1: conecta su salida al parlante
#define SPEAKER_BITS 0x03

#define MIN_FREQ 20       // con menos el divisor no entra en 16 bits
#define MAX_FREQ 20000

#define TICKS_PER_SECOND 18

static uint8_t playing = 0;
static uint64_t stopTick = 0;   // tick en el que hay que apagar

static void speakerOn(uint64_t freq) {
	uint16_t divisor = PIT_FREQUENCY / freq;
	outb(PIT_COMMAND, CHANNEL2_SQUARE_WAVE);
	outb(PIT_CHANNEL2, divisor & 0xFF);     // byte bajo
	outb(PIT_CHANNEL2, divisor >> 8);       // byte alto
	outb(SPEAKER_PORT, inb(SPEAKER_PORT) | SPEAKER_BITS);   // solo prendo mis bits
}

void sound_stop(void) {
	outb(SPEAKER_PORT, inb(SPEAKER_PORT) & ~SPEAKER_BITS);  // solo apago mis bits
	playing = 0;
}

int64_t sound_beep(uint64_t freq, uint64_t ms) {
	if (freq == 0 || ms == 0) {
		sound_stop();
		return 0;
	}
	if (freq < MIN_FREQ || freq > MAX_FREQ)
		return -1;

	uint64_t ticks = (ms * TICKS_PER_SECOND + 999) / 1000;  // redondea para arriba
	stopTick = ticks_elapsed() + ticks;
	playing = 1;
	speakerOn(freq);    // si ya sonaba otro beep, lo reemplaza
	return 0;
}

void sound_tick(void) {
	if (playing && ticks_elapsed() >= stopTick)
		sound_stop();
}
