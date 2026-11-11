#ifndef SYSCALLS_H
#define SYSCALLS_H

#include <stdint.h>

#define TICKS_PER_SECOND 18    // get_ticks avanza 18.2 veces por segundo (timer del kernel)

typedef struct {
	uint8_t  seconds;
	uint8_t  minutes;
	uint8_t  hours;
	uint8_t  day;
	uint8_t  month;
	uint16_t year;
} rtc_time_t;

typedef struct {
	uint32_t width;
	uint32_t height;
} screen_t;

typedef struct {
	uint64_t rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp;
	uint64_t r8, r9, r10, r11, r12, r13, r14, r15;
	uint64_t rip, rflags;
} registers_t;

int64_t  sys_read(uint64_t fd, char * buf, uint64_t count);
int64_t  sys_write(uint64_t fd, const char * buf, uint64_t count);
int64_t  sys_get_time(rtc_time_t * t);
uint64_t sys_get_ticks(void);
int64_t  sys_sleep(uint64_t ms);
int64_t  sys_clear_screen(void);
int64_t  sys_set_font_size(uint64_t scale);
int64_t  sys_draw_rect(uint64_t x, uint64_t y, uint64_t width, uint64_t height, uint64_t color);
int64_t  sys_screen_info(screen_t * s);
int64_t  sys_key_state(uint64_t scancode);
int64_t  sys_beep(uint64_t freq, uint64_t ms);
int64_t  sys_get_registers(registers_t * r);
int64_t  sys_set_hash(uint64_t hash);
uint64_t sys_get_hash(void);
uint64_t sys_get_hash_slow(void);   // igual que get_hash, sin el camino corto (para comparar)
int64_t  sys_draw_text(uint64_t x, uint64_t y, const char * str, uint64_t color, uint64_t scale);
uint64_t sys_rdtsc(void);           // ciclos de CPU (el kernel ejecuta rdtsc)

#endif