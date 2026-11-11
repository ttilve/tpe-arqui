#include <commands.h>
#include <stdio.h>
#include <string.h>
#include <syscalls.h>
#include <snake.h>
#include <cracker.h>

#define MIN_SCALE 1
#define MAX_SCALE 4
#define UTC_OFFSET (-3)
#define DEFAULT_FREQ 440
#define DEFAULT_MS   200

typedef struct {
	const char * name;
	const char * description;
	void (*function)(int argc, char * argv[]);
} command_t;

// Estas dos funciones no pueden ser static porque se usan en otro archivo (exceptions.asm en Userland)
void invalidOpcode(void);
void divisionByZero(void);

static void cmd_help(int argc, char * argv[]);
static void cmd_clear(int argc, char * argv[]);
static void cmd_time(int argc, char * argv[]);
static void cmd_zoom(int argc, char * argv[]);
static void cmd_args(int argc, char * argv[]);
static void cmd_div0(int argc, char * argv[]);
static void cmd_invop(int argc, char * argv[]);
static void cmd_inforeg(int argc, char * argv[]);
static void cmd_beep(int argc, char * argv[]);
static void cmd_snake(int argc, char * argv[]);
static void cmd_sethash(int argc, char * argv[]);
static void cmd_gethash(int argc, char * argv[]);
static void cmd_crack(int argc, char * argv[]);



static command_t commands[] = {
	{ "help",    "Muestra esta lista de comandos",          cmd_help    },
	{ "clear",   "Limpia la pantalla",                      cmd_clear   },
	{ "time",    "Muestra la fecha y hora (UTC-3)",         cmd_time    },
	{ "zoom",    "zoom in | zoom out: tamano del texto",    cmd_zoom    },
	{ "args",    "Muestra como se separan los argumentos",  cmd_args    },
	{ "div0",    "Provoca una division por cero",           cmd_div0    },
	{ "invop",   "Provoca un codigo de operacion invalido", cmd_invop   },
	{ "inforeg", "Muestra los registros guardados con F1",  cmd_inforeg },
	{ "beep",    "beep [freq] [ms]: suena el parlante",     cmd_beep    },
	{ "snake",   "Juego de la vibora (ESC para salir)",     cmd_snake   },
	{ "sethash", "sethash <hash>: carga el hash a crackear", cmd_sethash },
	{ "gethash", "Muestra el hash cargado",                 cmd_gethash },
	{ "crack",   "crack [1-4] [N]: busca la clave de N letras (4 = la mas rapida)", cmd_crack },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static int fontScale = MIN_SCALE;

int runCommand(int argc, char * argv[]) {
	for (uint64_t i = 0; i < COMMAND_COUNT; i++) {
		if (strcmp(argv[0], commands[i].name) == 0) {
			commands[i].function(argc, argv);
			return 1;
		}
	}
	return 0;
}

static void cmd_help(int argc, char * argv[]) {
	printf("Comandos disponibles:\n");
	for (uint64_t i = 0; i < COMMAND_COUNT; i++)
		printf("  %s - %s\n", commands[i].name, commands[i].description);
}

static void cmd_clear(int argc, char * argv[]) {
	sys_clear_screen();
}

static int isLeapYear(int year) {
	return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

static int daysInMonth(int month, int year) {
	static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
	if (month == 2 && isLeapYear(year))
		return 29;
	return days[month - 1];
}

// El RTC da UTC: se pasa a UTC-3, corrigiendo el dia si se cruza la medianoche.
static void cmd_time(int argc, char * argv[]) {
	rtc_time_t t;
	sys_get_time(&t);

	int hours = t.hours + UTC_OFFSET;
	int day = t.day;
	int month = t.month;
	int year = t.year;

	if (hours < 0) {
		hours += 24;
		day--;
		if (day == 0) {
			month--;
			if (month == 0) {
				month = 12;
				year--;
			}
			day = daysInMonth(month, year);
		}
	}
	printf("%02d/%02d/%d %02d:%02d:%02d (UTC-3)\n", day, month, year, hours, t.minutes, t.seconds);
}

static void cmd_zoom(int argc, char * argv[]) {
	if (argc < 2) {
		fprintf(STDERR, "Uso: zoom in | zoom out\n");
		return;
	}
	if (strcmp(argv[1], "in") == 0) {
		if (fontScale == MAX_SCALE) {
			fprintf(STDERR, "Ya esta en el tamano maximo\n");
			return;
		}
		fontScale++;
	} else if (strcmp(argv[1], "out") == 0) {
		if (fontScale == MIN_SCALE) {
			fprintf(STDERR, "Ya esta en el tamano minimo\n");
			return;
		}
		fontScale--;
	} else {
		fprintf(STDERR, "Uso: zoom in | zoom out\n");
		return;
	}
	sys_set_font_size(fontScale);
}

static void cmd_args(int argc, char * argv[]) {
	printf("argc = %d\n", argc);
	for (int i = 0; i < argc; i++)
		printf("argv[%d] = [%s]\n", i, argv[i]);
}

static void cmd_div0(int argc, char * argv[]) {
	divisionByZero();
}

static void cmd_invop(int argc, char * argv[]) {
	invalidOpcode();
}

static void cmd_inforeg(int argc, char * argv[]) {
	registers_t r;                         // Aca el kernel va a copiar el snapshot
	if (sys_get_registers(&r) == -1) {
		fprintf(STDERR, "No hay registros guardados: apreta F1 primero\n");
		return;
	}
	printf("RAX: 0x%lX\n", r.rax);
	printf("RBX: 0x%lX\n", r.rbx);
	printf("RCX: 0x%lX\n", r.rcx);
	printf("RDX: 0x%lX\n", r.rdx);
	printf("RSI: 0x%lX\n", r.rsi);
	printf("RDI: 0x%lX\n", r.rdi);
	printf("RBP: 0x%lX\n", r.rbp);
	printf("RSP: 0x%lX\n", r.rsp);
	printf("R8 : 0x%lX\n", r.r8);
	printf("R9 : 0x%lX\n", r.r9);
	printf("R10: 0x%lX\n", r.r10);
	printf("R11: 0x%lX\n", r.r11);
	printf("R12: 0x%lX\n", r.r12);
	printf("R13: 0x%lX\n", r.r13);
	printf("R14: 0x%lX\n", r.r14);
	printf("R15: 0x%lX\n", r.r15);
	printf("RIP: 0x%lX\n", r.rip);
	printf("RFLAGS: 0x%lX\n", r.rflags);
}

// beep no bloquea: el prompt vuelve enseguida y el timer apaga el sonido
static void cmd_beep(int argc, char * argv[]) {
	uint64_t freq = DEFAULT_FREQ;
	uint64_t ms = DEFAULT_MS;
	if ((argc > 1 && !strToUint(argv[1], &freq)) || (argc > 2 && !strToUint(argv[2], &ms))) {
		fprintf(STDERR, "Uso: beep [freq] [ms]\n");
		return;
	}
	if (sys_beep(freq, ms) < 0)
		fprintf(STDERR, "Frecuencia invalida: tiene que estar entre 20 y 20000 Hz\n");
}

static void cmd_snake(int argc, char * argv[]) {
	snake_run();
}

// Guarda en el kernel el hash que despues va a buscar crack (syscall 12)
static void cmd_sethash(int argc, char * argv[]) {
	uint64_t hash;
	if (argc < 2) {
		fprintf(STDERR, "Uso: sethash <hash> (decimal o hexa con 0x)\n");
		return;
	}
	if (!strToUint(argv[1], &hash)) {
		fprintf(STDERR, "Hash invalido: tiene que ser un numero de hasta 64 bits (decimal o hexa con 0x)\n");
		return;
	}
	sys_set_hash(hash);
	printf("Hash cargado: 0x%lX\n", hash);
}

// Lee el hash guardado en el kernel (syscall 13)
static void cmd_gethash(int argc, char * argv[]) {
	printf("Hash: 0x%lX\n", sys_get_hash());
}

// crack [version] [N]: sin argumentos usa la 4 (la mas rapida) y claves de 5 letras
static void cmd_crack(int argc, char * argv[]) {
	uint64_t version = 4;
	uint64_t len = DEFAULT_LEN;
	if (argc > 1 && (!strToUint(argv[1], &version) || version < 1 || version > 4)) {
		fprintf(STDERR, "Uso: crack [1-4] [N]\n");
		return;
	}
	if (argc > 2 && (!strToUint(argv[2], &len) || len < 1 || len > MAX_LEN)) {
		fprintf(STDERR, "N tiene que estar entre 1 y %d\n", MAX_LEN);
		return;
	}
	crack(version, len);
}