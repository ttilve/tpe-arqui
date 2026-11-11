// Version 4: el mismo codigo que la V3, pero el compilador lo optimiza (-O2).
// El resto del userland se compila sin optimizar (-O0). El pragma aplica solo a este archivo.
#pragma GCC optimize ("O2")

#include <cracker.h>
#include <syscalls.h>

// Igual que crackPrefix de cracker.c, con sys_get_hash fija (la de la V3)
int crackFast(char * word, int pos, int len, uint64_t h) {
	if (pos == len - 1) {
		uint64_t hl = h * 33 + 'a';
		for (char c = 'a'; c <= 'z'; c++, hl++) {
			// sys_get_hash esta en asm: el compilador no puede sacarla del for
			if (hl == sys_get_hash()) {
				word[pos] = c;
				return 1;
			}
		}
		return 0;
	}
	for (char c = 'a'; c <= 'z'; c++) {
		word[pos] = c;
		if (crackFast(word, pos + 1, len, h * 33 + c))
			return 1;
	}
	return 0;
}
