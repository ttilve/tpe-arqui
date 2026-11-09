#include <snake.h>
#include <syscalls.h>
#include <stdio.h>

#define COLS 40
#define ROWS 30
#define MAX_LEN (COLS * ROWS)
#define START_LEN 4

// scancodes
#define KEY_ESC   0x01
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D

#define TICKS_PER_MOVE 3    // 18 ticks por segundo: 6 pasos por segundo

#define COLOR_BG     0x000000
#define COLOR_BORDER 0x808080
#define COLOR_BODY   0x00C000
#define COLOR_HEAD   0x80FF80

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

// tamano de cada celda en pixeles y donde arranca la grilla en la pantalla
static uint64_t cell;
static uint64_t offsetX;
static uint64_t offsetY;

static void drawCell(point_t p, uint32_t color) {
	// deja 1 pixel de separacion entre celdas
	sys_draw_rect(offsetX + p.x * cell + 1, offsetY + p.y * cell + 1, cell - 2, cell - 2, color);
}

// calcula el tamano de celda segun la pantalla y dibuja el borde
static void initBoard(void) {
	screen_t s;
	sys_screen_info(&s);

	// se reserva una celda de margen de cada lado para el borde
	uint64_t cw = s.width / (COLS + 2);
	uint64_t ch = s.height / (ROWS + 2);
	cell = cw < ch ? cw : ch;
	offsetX = (s.width - COLS * cell) / 2;
	offsetY = (s.height - ROWS * cell) / 2;

	uint64_t border = cell / 4;
	sys_clear_screen();
	sys_draw_rect(offsetX - border, offsetY - border, COLS * cell + 2 * border, ROWS * cell + 2 * border, COLOR_BORDER);
	sys_draw_rect(offsetX, offsetY, COLS * cell, ROWS * cell, COLOR_BG);
}

// vibora horizontal en el centro, mirando a la derecha
static void initSnake(void) {
	snake.len = START_LEN;
	snake.head = START_LEN - 1;
	for (int i = 0; i < START_LEN; i++) {
		snake.body[i].x = COLS / 2 - (START_LEN - 1) + i;
		snake.body[i].y = ROWS / 2;
		drawCell(snake.body[i], i == snake.head ? COLOR_HEAD : COLOR_BODY);
	}
	snake.dir.x = 1;
	snake.dir.y = 0;
	snake.nextDir = snake.dir;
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

// avanza un paso: cabeza nueva adelante, se borra la ultima celda de la cola
static void step(void) {
	snake.dir = snake.nextDir;
	point_t oldHead = snake.body[snake.head];
	point_t newHead = { oldHead.x + snake.dir.x, oldHead.y + snake.dir.y };

	if (!isInside(newHead))     // por ahora la pared la frena
		return;

	int tail = (snake.head - snake.len + 1 + MAX_LEN) % MAX_LEN;
	drawCell(snake.body[tail], COLOR_BG);

	snake.head = (snake.head + 1) % MAX_LEN;
	snake.body[snake.head] = newHead;

	drawCell(oldHead, COLOR_BODY);
	drawCell(newHead, COLOR_HEAD);
}

// descarta lo que quedo en el buffer del teclado (el ESC, por ejemplo)
// para que no le llegue a la shell
static void flushKeyboard(void) {
	char c;
	while (sys_read(STDIN, &c, 1) > 0)
		;
}

void snake_run(void) {
	initBoard();
	initSnake();

	uint64_t lastMove = sys_get_ticks();
	while (!sys_key_state(KEY_ESC)) {
		readInput();
		if (sys_get_ticks() - lastMove >= TICKS_PER_MOVE) {
			step();
			lastMove = sys_get_ticks();
		}
		sys_sleep(1);       // duerme hasta el proximo tick
	}

	flushKeyboard();
	sys_clear_screen();
}
