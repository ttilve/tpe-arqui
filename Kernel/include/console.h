#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdint.h>

void consolePutChar(char c, uint32_t color);
void consolePrint(const char * str, uint32_t color);
void consoleNewline(void);
void consoleBackspace(void);
void consoleClear(void);
void consoleSetScale(uint64_t newScale);

void consolePrintBase(uint64_t value, uint32_t base, uint32_t color);
void consolePrintDec(uint64_t value, uint32_t color);
void consolePrintHex(uint64_t value, uint32_t color);

#endif