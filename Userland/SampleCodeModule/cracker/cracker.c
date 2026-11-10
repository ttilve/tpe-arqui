#include <cracker.h>
#include <stdio.h>
#include <syscalls.h>

#define LEN 5 // Cantidad de letras de la clave

uint64_t _rdtsc(void);    // Esta en asm/rdtsc.asm

// Funcion de hash de la catedra
static uint64_t hash(const char * str) {
	uint64_t h = 5381;
	int c;
	while ((c = (unsigned char) *str++))
		h = ((h << 5) + h) + c;    // h * 33 + c
	return h;
}

// Cuantos ciclos de CPU hay en un segundo: los cuento durante 18 ticks del timer
static uint64_t cyclesPerSecond(void) {
	uint64_t t = sys_get_ticks();
	while (sys_get_ticks() == t)       // Espero a que empiece un tick nuevo
		;
	uint64_t start = _rdtsc();
	t = sys_get_ticks();
	while (sys_get_ticks() - t < 18)
		;
	return (_rdtsc() - start) * 182 / 180;    // El timer da 18.2 ticks por segundo, no 18
}

// Version 1: prueba todas las palabras desde aaaaa y calcula el hash entero en cada intento
static int crackV1(char * word) {
	word[LEN] = 0;
	for (word[0] = 'a'; word[0] <= 'z'; word[0]++)
		for (word[1] = 'a'; word[1] <= 'z'; word[1]++)
			for (word[2] = 'a'; word[2] <= 'z'; word[2]++)
				for (word[3] = 'a'; word[3] <= 'z'; word[3]++)
					for (word[4] = 'a'; word[4] <= 'z'; word[4]++)
						if (hash(word) == sys_get_hash())    // Pide el hash al kernel en cada intento
							return 1;
	return 0;
}

void crack(void) {
	char word[LEN + 1];
	printf("Calibrando el reloj...\n");
	uint64_t cps = cyclesPerSecond();

	printf("Buscando...\n");
	uint64_t start = _rdtsc();
	int found = crackV1(word);
	uint64_t cycles = _rdtsc() - start;
	uint64_t ms = cycles * 1000 / cps;

	if (found)
		printf("Clave: %s\n", word);
	else
		fprintf(STDERR, "No hay ninguna clave de %d letras con ese hash\n", LEN);
	printf("Tiempo: %lu.%03lu segundos (%lu ciclos)\n", ms / 1000, ms % 1000, cycles);
}