#include <shell.h>
#include <commands.h>
#include <stdio.h>
#include <syscalls.h>

#define MAX_LINE 128
#define MAX_ARGS 8
#define PROMPT   "$> "


static int parseLine(char * line, char * argv[]) {
	int argc = 0;
	char * p = line;
	while (*p != 0 && argc < MAX_ARGS) {
		while (*p == ' ')
			p++;
		if (*p == 0)
			break;
		argv[argc++] = p;
		while (*p != 0 && *p != ' ')
			p++;
		if (*p == ' ')
			*p++ = 0;
	}
	return argc;
}

void shell_run(void) {
	char line[MAX_LINE];
	char * argv[MAX_ARGS];

	// la shell tambien arranca de cero despues de una excepcion: el kernel
	// puede haber quedado con otro zoom, asi que se vuelve al tamano 1
	sys_set_font_size(1);
	sys_clear_screen();
	printf("Bienvenido! Escribi 'help' para ver los comandos.\n\n");

	while (1) {
		print(PROMPT);
		readLine(line, MAX_LINE);
		int argc = parseLine(line, argv);
		if (argc == 0)
			continue;
		if (!runCommand(argc, argv))
			fprintf(STDERR, "Comando desconocido: %s\n", argv[0]);
	}
}