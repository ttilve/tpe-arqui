#include <string.h>
#include <stdint.h>

uint64_t strlen(const char * s) {
	uint64_t len = 0;
	while (s[len] != 0)
		len++;
	return len;
}

int strcmp(const char * a, const char * b) {
	while (*a != 0 && *a == *b) {
		a++;
		b++;
	}
	return (unsigned char) *a - (unsigned char) *b;
}

int strncmp(const char * a, const char * b, uint64_t n) {
	while (n > 0 && *a != 0 && *a == *b) {
		a++;
		b++;
		n--;
	}
	if (n == 0)
		return 0;
	return (unsigned char) *a - (unsigned char) *b;
}

char * strcpy(char * dst, const char * src) {
	char * d = dst;
	while ((*d++ = *src++) != 0)
		;
	return dst;
}

static int digitValue(char c) {
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'a' && c <= 'f') return c - 'a' + 10;
	if (c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

int strToUint(const char * s, uint64_t * out) {
	uint64_t base = 10;
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		base = 16;
		s += 2;
	}
	if (*s == 0)
		return 0;
	uint64_t value = 0;
	for (; *s != 0; s++) {
		int d = digitValue(*s);
		if (d < 0 || (uint64_t) d >= base)
			return 0;
		if (value > (UINT64_MAX - d) / base)    // value * base + d no entra en 64 bits
			return 0;
		value = value * base + d;
	}
	*out = value;
	return 1;
}