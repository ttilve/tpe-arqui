#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#define TICKS_PER_SECOND 18    // el PIT interrumpe 18.2 veces por segundo; redondeamos a 18

void timer_handler(void);
uint64_t ticks_elapsed(void);

#endif