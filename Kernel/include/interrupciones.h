#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

void _cli(void);
void _sti(void);
void _hlt(void);
void picMasterMask(uint8_t mask);
void picSlaveMask(uint8_t mask);

void _irq00Handler(void);
void _irq01Handler(void);

void _syscallHandler(void);
void _exception0Handler(void);
void _exception6Handler(void);

#endif