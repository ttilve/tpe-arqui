#include <keyboard.h>
#include <lib.h>

#define KBD_DATA_PORT   0x60
#define RELEASE_BIT     0x80
#define EXTENDED_PREFIX 0xE0
#define F1 0x3B	// Es el scancode de la tecla F1

#define LSHIFT    0x2A
#define RSHIFT    0x36
#define CAPS_LOCK 0x3A

#define BUFFER_SIZE 256

//scancode teclado US
static const char normalMap[128] = {
	0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
	'\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
	0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
	0, '\\','z','x','c','v','b','n','m',',','.','/', 0,
	'*', 0, ' '
};

//con shift apretado
static const char shiftMap[128] = {
	0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
	'\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
	0, 'A','S','D','F','G','H','J','K','L',':','"','~',
	0, '|','Z','X','C','V','B','N','M','<','>','?', 0,
	'*', 0, ' '
};

static uint8_t pressed[128];        // 1 si la tecla esta apretada 
static uint8_t shift = 0;
static uint8_t capsLock = 0;

static char buffer[BUFFER_SIZE];
static uint32_t readIdx = 0;
static uint32_t writeIdx = 0;

static void bufferPush(char c) {
	uint32_t next = (writeIdx + 1) % BUFFER_SIZE;
	if (next == readIdx)            // lleno: se descarta la tecla
		return;
	buffer[writeIdx] = c;
	writeIdx = next;
}

static uint8_t isLetter(char c) {
	return c >= 'a' && c <= 'z';
}

void keyboard_handler(stackRegisters_t * regs) {
	uint8_t scancode = inb(KBD_DATA_PORT);

	if (scancode == EXTENDED_PREFIX)        
		return;

	uint8_t released = scancode & RELEASE_BIT;
	uint8_t key = scancode & ~RELEASE_BIT;  

	pressed[key] = !released;

	// F1 guarda una copia de los registros en el momento que se apreto
	if (key == F1 && !released) {
		saveRegisters(regs);
		return;
	}

	if (key == LSHIFT || key == RSHIFT) {
		shift = !released;
		return;
	}
	if (released)                            
		return;
	if (key == CAPS_LOCK) {
		capsLock = !capsLock;
		return;
	}

	char c = normalMap[key];
	if (c == 0)
		return;

	uint8_t upper = shift;
	if (isLetter(c) && capsLock)
		upper = !upper;                      

	bufferPush(upper ? shiftMap[key] : c);
}


char keyboard_getChar(void) {
	if (readIdx == writeIdx)
		return 0;
	char c = buffer[readIdx];
	readIdx = (readIdx + 1) % BUFFER_SIZE;
	return c;
}

uint8_t keyboard_isPressed(uint8_t scancode) {
	return pressed[scancode & ~RELEASE_BIT];
}