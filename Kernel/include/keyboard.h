#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

void keyboard_handler(void);
char keyboard_getChar(void);
uint8_t keyboard_isPressed(uint8_t scancode);

#endif