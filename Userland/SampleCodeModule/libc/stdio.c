#include <stdio.h>
#include <string.h>
#include <syscalls.h>
#include <stdarg.h>

#define OUT_BUFFER_SIZE 256

void putChar(char c) {
	sys_write(STDOUT, &c, 1);
}


char getChar(void) {
	char c;
	while (sys_read(STDIN, &c, 1) == 0)
		sys_sleep(0);       // duerme la CPU hasta la proxima interrupcion en vez de preguntar sin parar
	return c;
}

void print(const char * s) {
	sys_write(STDOUT, s, strlen(s));
}

void printErr(const char * s) {
	sys_write(STDERR, s, strlen(s));
}


//printf arma el texto en un buffer y lo escribe con una sola syscall

typedef struct {
	uint64_t fd;
	char buf[OUT_BUFFER_SIZE];
	int len;
	int total;
} out_t;

static void outFlush(out_t * o) {
	if (o->len > 0)
		sys_write(o->fd, o->buf, o->len);
	o->len = 0;
}

static void outChar(out_t * o, char c) {
	if (o->len == OUT_BUFFER_SIZE)
		outFlush(o);
	o->buf[o->len++] = c;
	o->total++;
}

static void outString(out_t * o, const char * s) {
	while (*s != 0)
		outChar(o, *s++);
}

static void outNumber(out_t * o, uint64_t value, uint32_t base, int upper, int width, char pad) {
	char digits[65];
	int n = 0;
	const char * symbols = upper ? "0123456789ABCDEF" : "0123456789abcdef";
	do {
		digits[n++] = symbols[value % base];
		value /= base;
	} while (value != 0);
	while (n < width) {
		outChar(o, pad);
		width--;
	}
	while (n > 0)
		outChar(o, digits[--n]);
}

static int vfprintf(uint64_t fd, const char * fmt, va_list args) {
	out_t o;
	o.fd = fd;
	o.len = 0;
	o.total = 0;

	for (; *fmt != 0; fmt++) {
		if (*fmt != '%') {
			outChar(&o, *fmt);
			continue;
		}
		fmt++;

		char pad = ' ';
		if (*fmt == '0') {             
			pad = '0';
			fmt++;
		}
		int width = 0;
		while (*fmt >= '0' && *fmt <= '9') {
			width = width * 10 + (*fmt - '0');
			fmt++;
		}
		int isLong = 0;
		if (*fmt == 'l') {
			isLong = 1;
			fmt++;
		}

		switch (*fmt) {
			case 'd': {
				int64_t v = isLong ? va_arg(args, int64_t) : va_arg(args, int);
				if (v < 0) {
					outChar(&o, '-');
					v = -v;
					if (width > 0) width--;
				}
				outNumber(&o, (uint64_t) v, 10, 0, width, pad);
				break;
			}
			case 'u': {
				uint64_t v = isLong ? va_arg(args, uint64_t) : va_arg(args, unsigned int);
				outNumber(&o, v, 10, 0, width, pad);
				break;
			}
			case 'x':
			case 'X': {
				uint64_t v = isLong ? va_arg(args, uint64_t) : va_arg(args, unsigned int);
				outNumber(&o, v, 16, *fmt == 'X', width, pad);
				break;
			}
			case 's': {
				const char * s = va_arg(args, const char *);
				outString(&o, s != 0 ? s : "(null)");
				break;
			}
			case 'c':
				outChar(&o, (char) va_arg(args, int));
				break;
			case '%':
				outChar(&o, '%');
				break;
			case 0:                    // % al final del formato
				fmt--;
				break;
			default:                   // formato desconocido: se imprime tal cual
				outChar(&o, '%');
				outChar(&o, *fmt);
				break;
		}
	}
	outFlush(&o);
	return o.total;
}

int printf(const char * fmt, ...) {
	va_list args;
	va_start(args, fmt);
	int n = vfprintf(STDOUT, fmt, args);
	va_end(args);
	return n;
}

int fprintf(uint64_t fd, const char * fmt, ...) {
	va_list args;
	va_start(args, fmt);
	int n = vfprintf(fd, fmt, args);
	va_end(args);
	return n;
}



int readLine(char * buf, int max) {
	int len = 0;
	while (1) {
		char c = getChar();
		if (c == '\n') {
			putChar('\n');
			break;
		}
		if (c == '\b') {
			if (len > 0) {
				len--;
				putChar('\b');
			}
			continue;
		}
		if (len < max - 1) {
			buf[len++] = c;
			putChar(c);
		}
	}
	buf[len] = 0;
	return len;
}


int scanf(const char * fmt, ...) {
	char line[128];
	readLine(line, sizeof(line));

	va_list args;
	va_start(args, fmt);
	int assigned = 0;
	char * p = line;

	for (; *fmt != 0; fmt++) {
		if (*fmt != '%')
			continue;
		fmt++;
		while (*p == ' ')
			p++;
		if (*p == 0)
			break;

		if (*fmt == 'c') {
			*va_arg(args, char *) = *p++;
			assigned++;
			continue;
		}

		char token[64];                
		int t = 0;
		while (*p != 0 && *p != ' ' && t < 63)
			token[t++] = *p++;
		token[t] = 0;

		if (*fmt == 's') {
			strcpy(va_arg(args, char *), token);
			assigned++;
		} else if (*fmt == 'd' || *fmt == 'u' || *fmt == 'x') {
			int negative = (*fmt == 'd' && token[0] == '-');
			uint64_t v;
			char * digits = negative ? token + 1 : token;
			if (*fmt == 'x' && !(digits[0] == '0' && (digits[1] == 'x' || digits[1] == 'X'))) {
				char hex[66] = "0x";       
				strcpy(hex + 2, digits);
				if (!strToUint(hex, &v)) break;
			} else if (!strToUint(digits, &v)) {
				break;
			}
			*va_arg(args, int *) = negative ? -(int) v : (int) v;
			assigned++;
		}
	}
	va_end(args);
	return assigned;
}