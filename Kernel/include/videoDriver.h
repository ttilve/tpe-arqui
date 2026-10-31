#ifndef VIDEO_DRIVER_H
#define VIDEO_DRIVER_H

#include <stdint.h>

void putPixel(uint32_t hexColor, uint64_t x, uint64_t y);
void drawRect(uint32_t hexColor, uint64_t x, uint64_t y, uint64_t width, uint64_t height);
void drawChar(char c, uint32_t color, uint64_t x, uint64_t y, uint64_t scale);
void drawString(const char * str, uint32_t color, uint64_t x, uint64_t y, uint64_t scale);
#endif