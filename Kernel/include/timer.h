#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void timer_handler(void);
uint64_t ticks_elapsed(void);
uint64_t seconds_elapsed(void);

#endif