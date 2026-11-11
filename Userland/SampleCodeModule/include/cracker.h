#ifndef CRACKER_H
#define CRACKER_H

#include <stdint.h>

#define DEFAULT_LEN 5    // Largo de la clave si no se pasa N (como el ejemplo del enunciado)
#define MAX_LEN     6    // Con 7 letras la V4 tardaria cerca de una hora

// version 1 a 4 (ver Docs/informe.md, Kernel Cracker), len = cantidad de letras (1 a MAX_LEN)
void crack(int version, int len);

// Version 4: compilada con -O2 (cracker/crackFast.c)
// h = hash del prefijo word[0..pos-1]; se llama con pos = 0 y h = 5381
int crackFast(char * word, int pos, int len, uint64_t h);

#endif
