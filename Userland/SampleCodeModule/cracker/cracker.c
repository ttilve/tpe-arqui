#include <cracker.h>
#include <stdio.h>
#include <syscalls.h>

// Funcion de hash de la catedra
static uint64_t hash(const char * str) {
	uint64_t h = 5381;
	int c;
	while ((c = (unsigned char) *str++))
		h = ((h << 5) + h) + c;    // h * 33 + c
	return h;
}

// Cuantos ciclos de CPU hay en un segundo: los cuento durante 18 ticks del timer (TICKS_PER_SECOND)
static uint64_t cyclesPerSecond(void) {
	uint64_t t = sys_get_ticks();
	while (sys_get_ticks() == t)       // Espero a que empiece un tick nuevo
		;
	uint64_t start = sys_rdtsc();
	t = sys_get_ticks();
	while (sys_get_ticks() - t < TICKS_PER_SECOND)
		;
	return (sys_rdtsc() - start) * 182 / (TICKS_PER_SECOND * 10);    // El timer da 18.2 ticks por segundo, no 18
}

// Version 1: prueba todas las palabras desde aaa...a y calcula el hash entero en cada intento
// Hay un for por letra: cada llamada recursiva es el for de la letra siguiente,
// asi quedan N for anidados para cualquier N.
static int crackV1(char * word, int pos, int len) {
	for (word[pos] = 'a'; word[pos] <= 'z'; word[pos]++) {
		if (pos < len - 1) {
			if (crackV1(word, pos + 1, len))
				return 1;
		} else if (hash(word) == sys_get_hash_slow())    // Pide el hash al kernel en cada intento
			return 1;
	}
	return 0;
}

// Versiones 2 y 3: hash por prefijos
// h es el hash del prefijo word[0..pos-1]: cada for lo calcula una sola vez y se lo pasa
// al for de adentro. La V1 hacia N cuentas por palabra; esta hace 1 (el ultimo for solo suma 1).
// getHash: la V2 usa la syscall que pasa por C y la V3 la del camino corto en asm.
static int crackPrefix(char * word, int pos, int len, uint64_t h, uint64_t (*getHash)(void)) {
	if (pos == len - 1) {                          // Ultima letra
		uint64_t hl = h * 33 + 'a';                // Hash de "...a"
		for (char c = 'a'; c <= 'z'; c++, hl++) {  // De 'a' a 'b' el hash sube 1
			if (hl == getHash()) {                 // Sigue pidiendo el hash en cada intento
				word[pos] = c;
				return 1;
			}
		}
		return 0;
	}
	for (char c = 'a'; c <= 'z'; c++) {
		word[pos] = c;
		if (crackPrefix(word, pos + 1, len, h * 33 + c, getHash))
			return 1;
	}
	return 0;
}

void crack(int version, int len) {
	char word[MAX_LEN + 1];
	word[len] = 0;
	printf("Calibrando el reloj...\n");
	uint64_t cps = cyclesPerSecond();

	printf("Buscando con la version %d, claves de %d letras...\n", version, len);
	uint64_t start = sys_rdtsc();
	int found;
	if (version == 1)
		found = crackV1(word, 0, len);
	else if (version == 2)
		found = crackPrefix(word, 0, len, 5381, sys_get_hash_slow);
	else if (version == 3)
		found = crackPrefix(word, 0, len, 5381, sys_get_hash);
	else
		found = crackFast(word, 0, len, 5381);
	uint64_t cycles = sys_rdtsc() - start;
	uint64_t ms = cycles * 1000 / cps;

	if (found)
		printf("Clave: %s\n", word);
	else
		fprintf(STDERR, "No hay ninguna clave de %d letras con ese hash\n", len);
	printf("Tiempo: %lu.%03lu segundos (%lu ciclos)\n", ms / 1000, ms % 1000, cycles);
}
