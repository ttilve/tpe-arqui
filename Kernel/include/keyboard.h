#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <registers.h>
#include <stdint.h>

void keyboard_handler(stackRegisters_t * regs);
char keyboard_getChar(void);
uint8_t keyboard_isPressed(uint8_t scancode);

#endif