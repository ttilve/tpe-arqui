#include <snake.h>
#include <syscalls.h>
#include <stdio.h>
#include <string.h>

#define COLS 40
#define ROWS 30
#define MAX_LEN (COLS * ROWS)
#define START_LEN 4

// scancodes
#define KEY_ESC   0x01
#define KEY_ENTER 0x1C
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D

#define TICKS_PER_MOVE 3    // 18 ticks por segundo: 6 pasos por segundo

// fuente del kernel: 8x15 pixeles por caracter, por la escala (ver Docs/syscalls.md)
#define CHAR_W 8
#define CHAR_H 15
#define TEXT_SCALE 2
#define TEXT_W (CHAR_W * TEXT_SCALE)
#define TEXT_H (CHAR_H * TEXT_SCALE)
#define HUD_HEIGHT (TEXT_H + 10)    // franja de arriba para el puntaje

#define COLOR_BG     0x000000
#define COLOR_BORDER 0x808080
#define COLOR_BODY   0x00C000
#define COLOR_HEAD   0x80FF80
#define COLOR_FOOD   0xFF3030
#define COLOR_TEXT   0xFFFFFF

// sonidos (Hz y ms)
#define FREQ_EAT 880
#define MS_EAT   60
#define MS_NOTE  150

static const uint64_t loseMelody[] = { 440, 330, 220 };         // descendente
static const uint64_t winMelody[]  = { 523, 659, 784, 1047 };   // Do Mi Sol Do

// resultado de cada paso y de cada partida
#define ALIVE 0
#define LOST  1
#define WON   2
#define QUIT  3

typedef struct {
	int x, y;
} point_t;

typedef struct {
	point_t body[MAX_LEN];  // cola circular: body[head] es la cabeza
	int head;
	int len;
	point_t dir;            // hacia donde se movio en el ultimo paso
	point_t nextDir;        // lo que pidio el jugador para el proximo paso
} snake_t;

static snake_t snake;
static uint8_t occupied[ROWS][COLS];   // 1 si hay vibora en la celda: choques en O(1)
static point_t food;
static uint64_t score;
static uint64_t seed;

// tamano de cada celda en pixeles y donde arranca la grilla en la pantalla
static uint64_t cell;
static uint64_t offsetX;
static uint64_t offsetY;
static uint64_t border;
static uint64_t scoreX;     // donde se dibuja el numero del puntaje
static uint64_t textY;

// generador congruencial lineal: seed = seed * A + C
static uint64_t nextRandom(void) {
	seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
	return seed >> 33;      // los bits altos son los mas aleatorios
}

static void uintToStr(uint64_t value, char * buf) {
	char tmp[21];
	int n = 0;
	do {
		tmp[n++] = '0' + value % 10;
		value /= 10;
	} while (value > 0);
	for (int i = 0; i < n; i++)
		buf[i] = tmp[n - 1 - i];
	buf[n] = 0;
}

static void drawCell(point_t p, uint32_t color) {
	// deja 1 pixel de separacion entre celdas
	sys_draw_rect(offsetX + p.x * cell + 1, offsetY + p.y * cell + 1, cell - 2, cell - 2, color);
}

// tamano de celda segun la pantalla, dejando lugar arriba para el puntaje
static void initLayout(void) {
	screen_t s;
	sys_screen_info(&s);

	// se reserva una celda de margen de cada lado para el borde
	uint64_t cw = s.width / (COLS + 2);
	uint64_t ch = (s.height - HUD_HEIGHT) / (ROWS + 2);
	cell = cw < ch ? cw : ch;
	offsetX = (s.width - COLS * cell) / 2;
	offsetY = HUD_HEIGHT + (s.height - HUD_HEIGHT - ROWS * cell) / 2;
	border = cell / 4;
	textY = offsetY - border - TEXT_H - 4;
	scoreX = offsetX + strlen("Puntaje: ") * TEXT_W;
}

static void drawScore(void) {
	char buf[21];
	uintToStr(score, buf);
	// el texto tiene fondo transparente: primero se borra el numero anterior
	sys_draw_rect(scoreX, textY, 10 * TEXT_W, TEXT_H, COLOR_BG);
	sys_draw_text(scoreX, textY, buf, COLOR_TEXT, TEXT_SCALE);
}

static void drawBoard(void) {
	sys_clear_screen();
	sys_draw_rect(offsetX - border, offsetY - border, COLS * cell + 2 * border, ROWS * cell + 2 * border, COLOR_BORDER);
	sys_draw_rect(offsetX, offsetY, COLS * cell, ROWS * cell, COLOR_BG);

	const char * help = "ESC: salir";
	sys_draw_text(offsetX, textY, "Puntaje: ", COLOR_TEXT, TEXT_SCALE);
	sys_draw_text(offsetX + COLS * cell - strlen(help) * TEXT_W, textY, help, COLOR_TEXT, TEXT_SCALE);
	drawScore();
}

static void occupy(point_t p, uint8_t value, uint32_t color) {
	occupied[p.y][p.x] = value;
	drawCell(p, color);
}

// vibora horizontal en el centro, mirando a la derecha
static void initSnake(void) {
	for (int y = 0; y < ROWS; y++)
		for (int x = 0; x < COLS; x++)
			occupied[y][x] = 0;

	snake.len = START_LEN;
	snake.head = START_LEN - 1;
	for (int i = 0; i < START_LEN; i++) {
		snake.body[i].x = COLS / 2 - (START_LEN - 1) + i;
		snake.body[i].y = ROWS / 2;
		occupy(snake.body[i], 1, i == snake.head ? COLOR_HEAD : COLOR_BODY);
	}
	snake.dir.x = 1;
	snake.dir.y = 0;
	snake.nextDir = snake.dir;
}

// elige al azar la k-esima celda libre: siempre termina, aunque la grilla este casi llena
static void placeFood(void) {
	uint64_t k = nextRandom() % (MAX_LEN - snake.len);
	for (int y = 0; y < ROWS; y++) {
		for (int x = 0; x < COLS; x++) {
			if (occupied[y][x])
				continue;
			if (k == 0) {
				food.x = x;
				food.y = y;
				drawCell(food, COLOR_FOOD);
				return;
			}
			k--;
		}
	}
}

// no deja girar 180 grados: la cabeza se meteria en el cuello
static void setDir(int dx, int dy) {
	if (dx == -snake.dir.x && dy == -snake.dir.y)
		return;
	snake.nextDir.x = dx;
	snake.nextDir.y = dy;
}

static void readInput(void) {
	if (sys_key_state(KEY_UP))
		setDir(0, -1);
	if (sys_key_state(KEY_DOWN))
		setDir(0, 1);
	if (sys_key_state(KEY_LEFT))
		setDir(-1, 0);
	if (sys_key_state(KEY_RIGHT))
		setDir(1, 0);
}

static int isInside(point_t p) {
	return p.x >= 0 && p.x < COLS && p.y >= 0 && p.y < ROWS;
}

// avanza un paso. Si come, la cola no se mueve y la vibora crece
static int step(void) {
	snake.dir = snake.nextDir;
	point_t oldHead = snake.body[snake.head];
	point_t newHead = { oldHead.x + snake.dir.x, oldHead.y + snake.dir.y };

	if (!isInside(newHead))
		return LOST;

	int ate = newHead.x == food.x && newHead.y == food.y;
	if (!ate) {
		// la cola se libera antes de chequear el choque:
		// la cabeza puede entrar en la celda que la cola deja libre
		int tail = (snake.head - snake.len + 1 + MAX_LEN) % MAX_LEN;
		occupy(snake.body[tail], 0, COLOR_BG);
		snake.len--;
	}

	if (occupied[newHead.y][newHead.x])
		return LOST;

	snake.head = (snake.head + 1) % MAX_LEN;
	snake.body[snake.head] = newHead;
	snake.len++;
	occupy(oldHead, 1, COLOR_BODY);
	occupy(newHead, 1, COLOR_HEAD);

	if (ate) {
		sys_beep(FREQ_EAT, MS_EAT);     // no bloquea: el juego sigue mientras suena
		score++;
		drawScore();
		if (snake.len == MAX_LEN)
			return WON;
		placeFood();
	}
	return ALIVE;
}

// juega una partida y devuelve como termino
static int playRound(void) {
	score = 0;
	drawBoard();
	initSnake();
	placeFood();

	uint64_t lastMove = sys_get_ticks();
	while (1) {
		if (sys_key_state(KEY_ESC))
			return QUIT;
		readInput();
		if (sys_get_ticks() - lastMove >= TICKS_PER_MOVE) {
			int result = step();
			if (result != ALIVE)
				return result;
			lastMove = sys_get_ticks();
		}
		sys_sleep(1);       // duerme hasta el proximo tick
	}
}

static void drawCentered(const char * s, uint64_t y) {
	uint64_t w = strlen(s) * TEXT_W;
	uint64_t gridW = COLS * cell;
	uint64_t x = w < gridW ? offsetX + (gridW - w) / 2 : offsetX;
	sys_draw_text(x, y, s, COLOR_TEXT, TEXT_SCALE);
}

// la partida ya termino: aca si se espera entre nota y nota
static void playMelody(const uint64_t * notes, int count) {
	for (int i = 0; i < count; i++) {
		sys_beep(notes[i], MS_NOTE);
		sys_sleep(MS_NOTE);
	}
}

// muestra el resultado y espera ENTER (otra partida) o ESC (salir)
static int askPlayAgain(int result) {
	uint64_t y = offsetY + (ROWS * cell) / 2 - TEXT_H * 2;
	sys_draw_rect(offsetX, y - TEXT_H / 2, COLS * cell, TEXT_H * 4, COLOR_BG);
	drawCentered(result == WON ? "GANASTE!" : "FIN DEL JUEGO", y);
	drawCentered("ENTER: jugar de nuevo   ESC: salir", y + TEXT_H * 2);

	if (result == WON)
		playMelody(winMelody, sizeof(winMelody) / sizeof(winMelody[0]));
	else
		playMelody(loseMelody, sizeof(loseMelody) / sizeof(loseMelody[0]));

	while (1) {
		if (sys_key_state(KEY_ENTER))
			return 1;
		if (sys_key_state(KEY_ESC))
			return 0;
		sys_sleep(1);
	}
}

// descarta lo que quedo en el buffer del teclado (el ESC, por ejemplo)
// para que no le llegue a la shell
static void flushKeyboard(void) {
	char c;
	while (sys_read(STDIN, &c, 1) > 0)
		;
}

void snake_run(void) {
	seed = sys_get_ticks();     // los ticks desde que arranco la maquina cambian en cada partida
	initLayout();

	int again = 1;
	while (again) {
		int result = playRound();
		again = result != QUIT && askPlayAgain(result);
	}

	sys_beep(0, 0);     // corta cualquier sonido que haya quedado
	flushKeyboard();
	sys_clear_screen();
}
