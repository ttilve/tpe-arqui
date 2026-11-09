#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

// Prende el parlante a freq Hz y lo apaga el timer despues de ms milisegundos.
// No bloquea. freq = 0 o ms = 0 apaga el sonido. Devuelve -1 si freq no es valida.
int64_t sound_beep(uint64_t freq, uint64_t ms);

void sound_stop(void);

// La llama el timer en cada tick: apaga el sonido cuando se cumple el tiempo
void sound_tick(void);

#endif
