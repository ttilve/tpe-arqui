#ifndef SYSCALLS_H
#define SYSCALLS_H

#include <stdint.h>

typedef struct {
	uint32_t width;
	uint32_t height;
} screen_t;

uint64_t syscallDispatcher(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t id);

#endif