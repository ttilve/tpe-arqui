#ifndef STRING_H
#define STRING_H

#include <stdint.h>

uint64_t strlen(const char * s);
int strcmp(const char * a, const char * b);
int strncmp(const char * a, const char * b, uint64_t n);
char * strcpy(char * dst, const char * src);
int strToUint(const char * s, uint64_t * out);   // decimal o hexa con 0x; 0 si es invalido o no entra en 64 bits

#endif