// Version 4: el mismo codigo que la V3, pero el compilador lo optimiza (-O2).
// El resto del userland se compila sin optimizar (-O0). El pragma aplica solo a este archivo.
#pragma GCC optimize ("O2")

#include <cracker.h>
#include <syscalls.h>

#define LEN 5

int crackFast(char * word) {
	word[LEN] = 0;
	for (char a = 'a'; a <= 'z'; a++) {
		uint64_t h1 = 5381 * 33 + a;
		for (char b = 'a'; b <= 'z'; b++) {
			uint64_t h2 = h1 * 33 + b;
			for (char c = 'a'; c <= 'z'; c++) {
				uint64_t h3 = h2 * 33 + c;
				for (char d = 'a'; d <= 'z'; d++) {
					uint64_t h4 = h3 * 33 + d;
					uint64_t h5 = h4 * 33 + 'a';
					for (char e = 'a'; e <= 'z'; e++, h5++) {
						// sys_get_hash esta en asm: el compilador no puede sacarla del for
						if (h5 == sys_get_hash()) {
							word[0] = a; word[1] = b; word[2] = c; word[3] = d; word[4] = e;
							return 1;
						}
					}
				}
			}
		}
	}
	return 0;
}
