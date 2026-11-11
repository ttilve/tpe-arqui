#include <snake.h>
#include <syscalls.h>
#include <stdio.h>
#include <string.h>

#define COLS 40
#define ROWS 30
#define MAX_LEN (COLS * ROWS)
#define START_LEN 4
#define MAX_PLAYERS 2

// scancodes
#define KEY_ESC   0x01
#define KEY_1     0x02
#define KEY_2     0x03
#define KEY_3     0x04
#define KEY_ENTER 0x1C
#define KEY_UP    0x48
#define KEY_DOWN  0x50
#define KEY_LEFT  0x4B
#define KEY_RIGHT 0x4D
#define KEY_W     0x11
#define KEY_A     0x1E
#define KEY_S     0x1F
#define KEY_D     0x20

#define TICKS_PER_MOVE 3    // 18 ticks por segundo: 6 pasos por segundo

// fuente del kernel: 8x15 pixeles por caracter, por la escala (ver Docs/syscalls.md)
#define CHAR_W 8
#define CHAR_H 15
#define TEXT_SCALE  2
#define TITLE_SCALE 4
#define TEXT_W (CHAR_W * TEXT_SCALE)
#define TEXT_H (CHAR_H * TEXT_SCALE)
#define HUD_HEIGHT (TEXT_H + 10)    // franja de arriba para el puntaje
#define SCORE_DIGITS 4              // lugar reservado para el numero

#define COLOR_BG     0x000000
#define COLOR_BORDER 0x808080
#define COLOR_FOOD   0xFF3030
#define COLOR_TEXT   0xFFFFFF
#define COLOR_TITLE  0x80FF80   // verde, como la cabeza del jugador de las flechas

// sonidos (Hz y ms)
#define FREQ_EAT 880
#define MS_EAT   60
#define MS_NOTE  150

static const uint64_t loseMelody[] = { 440, 330, 220 };         // descendente
static const uint64_t winMelody[]  = { 523, 659, 784, 1047 };   // Do Mi Sol Do

// resultado de cada paso y de cada partida
#define ALIVE 0
#define OVER  1
#define QUIT  2

// modos de juego (la opcion del menu)
#define MODE_EXIT   0
#define MODE_SINGLE 1
#define MODE_VERSUS 2
#define MODE_CPU    3

typedef struct {
	int x, y;
} point_t;

typedef struct {
	point_t body[MAX_LEN];  // cola circular: body[head] es la cabeza
	int head;
	int len;
	point_t dir;            // hacia donde se movio en el ultimo paso
	point_t nextDir;        // lo que pidio el jugador para el proximo paso
	uint64_t score;
	uint64_t scoreX;        // donde se dibuja su puntaje
	// configuracion de cada jugador, segun el modo
	uint8_t isCpu;          // 1 si lo maneja la computadora en vez de las teclas
	uint8_t keyUp, keyDown, keyLeft, keyRight;
	uint32_t colorBody, colorHead;
	const char * name;
} player_t;

static player_t players[MAX_PLAYERS];

// las 4 direcciones posibles
static const int dirX[4] = { 0, 0, -1, 1 };
static const int dirY[4] = { -1, 1, 0, 0 };

static int numPlayers;
static int winner;      // indice del ganador; -1 si perdio (1 jugador) o empate (2 jugadores)
static uint8_t occupied[ROWS][COLS];   // 1 si hay vibora en la celda: choques en O(1)
static point_t food;
static uint64_t seed;

// tamano de cada celda en pixeles y donde arranca la grilla en la pantalla
static uint64_t cell;
static uint64_t offsetX;
static uint64_t offsetY;
static uint64_t border;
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

static int samePoint(point_t a, point_t b) {
	return a.x == b.x && a.y == b.y;
}

static int isInside(point_t p) {
	return p.x >= 0 && p.x < COLS && p.y >= 0 && p.y < ROWS;
}

static void drawCell(point_t p, uint32_t color) {
	// deja 1 pixel de separacion entre celdas
	sys_draw_rect(offsetX + p.x * cell + 1, offsetY + p.y * cell + 1, cell - 2, cell - 2, color);
}

static void drawCentered(const char * s, uint64_t y, uint64_t scale, uint32_t color) {
	uint64_t w = strlen(s) * CHAR_W * scale;
	uint64_t gridW = COLS * cell;
	uint64_t x = w < gridW ? offsetX + (gridW - w) / 2 : offsetX;
	sys_draw_text(x, y, s, color, scale);
}

// espera a que se suelte la tecla, para que no la tome la pantalla siguiente
static void waitRelease(uint8_t scancode) {
	while (sys_key_state(scancode))
		sys_sleep(1);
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
}

static void drawScore(player_t * p) {
	char buf[21];
	uintToStr(p->score, buf);
	// el texto tiene fondo transparente: primero se borra el numero anterior
	sys_draw_rect(p->scoreX, textY, SCORE_DIGITS * TEXT_W, TEXT_H, COLOR_BG);
	sys_draw_text(p->scoreX, textY, buf, p->colorHead, TEXT_SCALE);
}

// 1 jugador: "Puntaje" a la izquierda. 2 jugadores: cada uno arriba de su lado
static void drawHud(void) {
	const char * help = "ESC: menu";
	uint64_t gridRight = offsetX + COLS * cell;

	if (numPlayers == 1) {
		sys_draw_text(offsetX, textY, "Puntaje: ", COLOR_TEXT, TEXT_SCALE);
		players[0].scoreX = offsetX + strlen("Puntaje: ") * TEXT_W;
		sys_draw_text(gridRight - strlen(help) * TEXT_W, textY, help, COLOR_TEXT, TEXT_SCALE);
	} else {
		// el jugador 1 (WASD o CPU) arranca a la izquierda y Flechas a la derecha
		player_t * left = &players[1];
		player_t * right = &players[0];
		sys_draw_text(offsetX, textY, left->name, left->colorHead, TEXT_SCALE);
		left->scoreX = offsetX + (strlen(left->name) + 1) * TEXT_W;

		uint64_t rightX = gridRight - (strlen(right->name) + 1 + SCORE_DIGITS) * TEXT_W;
		sys_draw_text(rightX, textY, right->name, right->colorHead, TEXT_SCALE);
		right->scoreX = rightX + (strlen(right->name) + 1) * TEXT_W;

		drawCentered(help, textY, TEXT_SCALE, COLOR_TEXT);
	}
	for (int i = 0; i < numPlayers; i++)
		drawScore(&players[i]);
}

static void drawBoard(void) {
	sys_clear_screen();
	sys_draw_rect(offsetX - border, offsetY - border, COLS * cell + 2 * border, ROWS * cell + 2 * border, COLOR_BORDER);
	sys_draw_rect(offsetX, offsetY, COLS * cell, ROWS * cell, COLOR_BG);
}

static void occupy(point_t p, uint8_t value, uint32_t color) {
	occupied[p.y][p.x] = value;
	drawCell(p, color);
}

// pone la vibora con la cabeza en (x, y) mirando hacia (dx, dy); el cuerpo queda atras
static void initPlayer(player_t * p, int x, int y, int dx, int dy) {
	p->len = START_LEN;
	p->head = START_LEN - 1;
	for (int i = 0; i < START_LEN; i++) {
		int back = START_LEN - 1 - i;   // cuantas celdas atras de la cabeza
		p->body[i].x = x - dx * back;
		p->body[i].y = y - dy * back;
		occupy(p->body[i], 1, i == p->head ? p->colorHead : p->colorBody);
	}
	p->dir.x = dx;
	p->dir.y = dy;
	p->nextDir = p->dir;
	p->score = 0;
}

static void initPlayers(void) {
	for (int y = 0; y < ROWS; y++)
		for (int x = 0; x < COLS; x++)
			occupied[y][x] = 0;

	if (numPlayers == 1) {
		initPlayer(&players[0], COLS / 2, ROWS / 2, 1, 0);
	} else {
		// Flechas arranca en la posicion de la izquierda girada 180 grados:
		// los dos tienen las mismas celdas libres adelante, atras, arriba y abajo
		initPlayer(&players[0], COLS - 1 - COLS / 4, ROWS - 1 - ROWS / 3, -1, 0);    // Flechas, a la derecha
		initPlayer(&players[1], COLS / 4, ROWS / 3, 1, 0);                           // WASD o CPU, a la izquierda
	}
}

static int freeCells(void) {
	int used = 0;
	for (int i = 0; i < numPlayers; i++)
		used += players[i].len;
	return MAX_LEN - used;
}

// elige al azar la k-esima celda libre: siempre termina, aunque la grilla este casi llena
static void placeFood(void) {
	uint64_t k = nextRandom() % freeCells();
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
static void setDir(player_t * p, int dx, int dy) {
	if (dx == -p->dir.x && dy == -p->dir.y)
		return;
	p->nextDir.x = dx;
	p->nextDir.y = dy;
}

static void readInput(void) {
	for (int i = 0; i < numPlayers; i++) {
		player_t * p = &players[i];
		if (p->isCpu)
			continue;
		if (sys_key_state(p->keyUp))
			setDir(p, 0, -1);
		if (sys_key_state(p->keyDown))
			setDir(p, 0, 1);
		if (sys_key_state(p->keyLeft))
			setDir(p, -1, 0);
		if (sys_key_state(p->keyRight))
			setDir(p, 1, 0);
	}
}

static int isFree(point_t c) {
	return isInside(c) && !occupied[c.y][c.x];
}

static int freeNeighbours(point_t c) {
	int count = 0;
	for (int d = 0; d < 4; d++) {
		point_t n = { c.x + dirX[d], c.y + dirY[d] };
		count += isFree(n);
	}
	return count;
}

static int absInt(int v) {
	return v < 0 ? -v : v;
}

// distancia Manhattan: pasos en la grilla sin moverse en diagonal
static int distance(point_t a, point_t b) {
	return absInt(a.x - b.x) + absInt(a.y - b.y);
}

// estrategia greedy: entre las direcciones que no la matan en este paso, prefiere
// 1) no entrar en un callejon (celda sin vecinos libres)
// 2) acercarse a la comida
// 3) a igual distancia, la celda con mas vecinos libres
// Si no hay ninguna segura sigue derecho.
static void cpuChooseDir(player_t * p) {
	point_t h = p->body[p->head];
	int bestTrapped = 1, bestDist = 0, bestFree = 0, found = 0;

	for (int d = 0; d < 4; d++) {
		if (dirX[d] == -p->dir.x && dirY[d] == -p->dir.y)
			continue;               // vuelta en U
		point_t n = { h.x + dirX[d], h.y + dirY[d] };
		if (!isFree(n))
			continue;               // pared o vibora: choque seguro

		int nFree = freeNeighbours(n);
		int trapped = nFree == 0;
		int dist = distance(n, food);
		int better = !found
			|| trapped < bestTrapped
			|| (trapped == bestTrapped && dist < bestDist)
			|| (trapped == bestTrapped && dist == bestDist && nFree > bestFree);
		if (better) {
			found = 1;
			bestTrapped = trapped;
			bestDist = dist;
			bestFree = nFree;
			p->nextDir.x = dirX[d];
			p->nextDir.y = dirY[d];
		}
	}
}

static void freeTail(player_t * p) {
	int tail = (p->head - p->len + 1 + MAX_LEN) % MAX_LEN;
	occupy(p->body[tail], 0, COLOR_BG);
	p->len--;
}

// deshace freeTail: si la partida termina en este paso, la vibora se ve completa
static void restoreTail(player_t * p) {
	p->len++;
	int tail = (p->head - p->len + 1 + MAX_LEN) % MAX_LEN;
	occupy(p->body[tail], 1, p->colorBody);
}

static void advance(player_t * p, point_t newHead) {
	point_t oldHead = p->body[p->head];
	p->head = (p->head + 1) % MAX_LEN;
	p->body[p->head] = newHead;
	p->len++;
	occupy(oldHead, 1, p->colorBody);
	occupy(newHead, 1, p->colorHead);
}

// grilla llena: con 1 jugador gana; con 2 gana el de mas puntaje
static int bestByScore(void) {
	if (numPlayers == 1)
		return 0;
	if (players[0].score == players[1].score)
		return -1;
	return players[0].score > players[1].score ? 0 : 1;
}

// avanza un paso a todos los jugadores a la vez.
// Primero se calcula todo y recien despues se mueve: ninguno tiene ventaja por ir primero
static int step(void) {
	point_t newHead[MAX_PLAYERS];
	int ate[MAX_PLAYERS];
	int dead[MAX_PLAYERS];

	// 1. cabezas nuevas (la computadora decide aca, una vez por paso)
	for (int i = 0; i < numPlayers; i++) {
		player_t * p = &players[i];
		if (p->isCpu)
			cpuChooseDir(p);
		p->dir = p->nextDir;
		point_t h = p->body[p->head];
		newHead[i].x = h.x + p->dir.x;
		newHead[i].y = h.y + p->dir.y;
		ate[i] = samePoint(newHead[i], food);
	}

	// 2. si no comio, la cola se libera antes de chequear choques:
	//    se puede entrar en la celda que una cola deja libre
	for (int i = 0; i < numPlayers; i++)
		if (!ate[i])
			freeTail(&players[i]);

	// 3. choques, todos antes de mover a nadie
	int anyDead = 0;
	for (int i = 0; i < numPlayers; i++) {
		dead[i] = !isInside(newHead[i]) || occupied[newHead[i].y][newHead[i].x];
		anyDead |= dead[i];
	}
	if (numPlayers == 2 && samePoint(newHead[0], newHead[1])) {   // cabeza contra cabeza
		dead[0] = dead[1] = 1;
		anyDead = 1;
	}

	// 4. si murio uno gana el otro; si murieron los dos es empate
	if (anyDead) {
		for (int i = 0; i < numPlayers; i++)    // nadie se movio: vuelven las colas borradas en el paso 2
			if (!ate[i])
				restoreTail(&players[i]);
		winner = -1;
		if (numPlayers == 2 && dead[0] != dead[1])
			winner = dead[0] ? 1 : 0;
		return OVER;
	}

	for (int i = 0; i < numPlayers; i++)
		advance(&players[i], newHead[i]);

	for (int i = 0; i < numPlayers; i++) {
		if (ate[i]) {
			sys_beep(FREQ_EAT, MS_EAT);     // no bloquea: el juego sigue mientras suena
			players[i].score++;
			drawScore(&players[i]);
			if (freeCells() == 0) {
				winner = bestByScore();
				return OVER;
			}
			placeFood();
		}
	}
	return ALIVE;
}

// juega una partida y devuelve como termino
static int playRound(void) {
	drawBoard();
	initPlayers();
	drawHud();      // despues de initPlayers, con los puntajes en 0
	placeFood();

	uint64_t lastMove = sys_get_ticks();
	while (1) {
		if (sys_key_state(KEY_ESC))
			return QUIT;
		readInput();
		if (sys_get_ticks() - lastMove >= TICKS_PER_MOVE) {
			if (step() == OVER)
				return OVER;
			lastMove = sys_get_ticks();
		}
		sys_sleep(1);       // duerme hasta el proximo tick
	}
}

// la partida ya termino: aca si se espera entre nota y nota
static void playMelody(const uint64_t * notes, int count) {
	for (int i = 0; i < count; i++) {
		sys_beep(notes[i], MS_NOTE);
		sys_sleep(MS_NOTE);
	}
}

// muestra el resultado y espera ENTER (otra partida) o ESC (menu)
static int askPlayAgain(void) {
	char msg[32];
	uint32_t color = COLOR_TEXT;
	if (numPlayers == 1) {
		strcpy(msg, winner == 0 ? "GANASTE!" : "FIN DEL JUEGO");
	} else if (winner < 0) {
		strcpy(msg, "EMPATE");
	} else {
		strcpy(msg, "GANA ");
		strcpy(msg + strlen(msg), players[winner].name);
		color = players[winner].colorHead;
	}

	uint64_t y = offsetY + (ROWS * cell) / 2 - TEXT_H * 2;
	sys_draw_rect(offsetX, y - TEXT_H / 2, COLS * cell, TEXT_H * 4, COLOR_BG);
	drawCentered(msg, y, TEXT_SCALE, color);
	drawCentered("ENTER: jugar de nuevo   ESC: menu", y + TEXT_H * 2, TEXT_SCALE, COLOR_TEXT);

	if (winner >= 0)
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

static void configure(player_t * p, const char * name, uint32_t body, uint32_t head, uint8_t isCpu,
		uint8_t up, uint8_t down, uint8_t left, uint8_t right) {
	p->name = name;
	p->colorBody = body;
	p->colorHead = head;
	p->isCpu = isCpu;
	p->keyUp = up;
	p->keyDown = down;
	p->keyLeft = left;
	p->keyRight = right;
}

// jugador 0: siempre las flechas. Jugador 1: WASD o la computadora
static void setupMode(int mode) {
	numPlayers = mode == MODE_SINGLE ? 1 : 2;
	configure(&players[0], "Flechas", 0x00C000, 0x80FF80, 0, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT);
	if (mode == MODE_VERSUS)
		configure(&players[1], "WASD", 0x2060FF, 0x80B0FF, 0, KEY_W, KEY_S, KEY_A, KEY_D);
	else
		configure(&players[1], "CPU", 0xC08000, 0xFFD040, 1, 0, 0, 0, 0);
}

// devuelve el modo elegido, o MODE_EXIT para volver a la shell
static int menu(void) {
	sys_clear_screen();
	uint64_t y = offsetY + ROWS * cell / 4;
	drawCentered("SNAKE", y, TITLE_SCALE, COLOR_TITLE);
	y += CHAR_H * TITLE_SCALE + TEXT_H * 2;
	drawCentered("1 - Un jugador (flechas)", y, TEXT_SCALE, COLOR_TEXT);
	y += TEXT_H * 2;
	drawCentered("2 - Dos jugadores (WASD vs flechas)", y, TEXT_SCALE, COLOR_TEXT);
	y += TEXT_H * 2;
	drawCentered("3 - Contra la computadora (flechas)", y, TEXT_SCALE, COLOR_TEXT);
	y += TEXT_H * 2;
	drawCentered("ESC - Volver a la shell", y, TEXT_SCALE, COLOR_TEXT);

	while (1) {
		if (sys_key_state(KEY_1))
			return MODE_SINGLE;
		if (sys_key_state(KEY_2))
			return MODE_VERSUS;
		if (sys_key_state(KEY_3))
			return MODE_CPU;
		if (sys_key_state(KEY_ESC))
			return MODE_EXIT;
		sys_sleep(1);
	}
}

// descarta lo que quedo en el buffer del teclado (el ESC, las letras WASD)
// para que no le llegue a la shell
static void flushKeyboard(void) {
	char c;
	while (sys_read(STDIN, &c, 1) > 0)
		;
}

void snake_run(void) {
	seed = sys_get_ticks();     // los ticks desde que arranco la maquina cambian en cada partida
	initLayout();

	int mode;
	while ((mode = menu()) != MODE_EXIT) {
		setupMode(mode);
		int again = 1;
		while (again) {
			int result = playRound();
			again = result != QUIT && askPlayAgain();
		}
		sys_beep(0, 0);
		waitRelease(KEY_ESC);   // si no, el menu veria el ESC apretado y saldria
	}

	sys_beep(0, 0);     // corta cualquier sonido que haya quedado
	flushKeyboard();
	sys_clear_screen();
}
