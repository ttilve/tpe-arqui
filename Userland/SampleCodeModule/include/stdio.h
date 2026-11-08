#ifndef STDIO_H
#define STDIO_H

#include <stdint.h>

#define STDIN  0
#define STDOUT 1
#define STDERR 2

void putChar(char c);
char getChar(void);
void print(const char * s);
void printErr(const char * s);
int  printf(const char * fmt, ...);
int  fprintf(uint64_t fd, const char * fmt, ...);
int  readLine(char * buf, int max);
int  scanf(const char * fmt, ...);

#endif