#include <console.h>
#include <videoDriver.h>
#include <lib.h>

#define BG_COLOR 0x00000000

static uint64_t cursorX = 0;    // donde va la proxima letra (en pixeles)
static uint64_t cursorY = 0;
static uint64_t scale = 1;

static uint64_t charW(void) { return getCharWidth() * scale; }
static uint64_t charH(void) { return getCharHeight() * scale; }

void consoleNewline(void) {
    cursorX = 0;
    cursorY += charH();
    if (cursorY + charH() > getScreenHeight()) {   // si la nueva linea no entra en la pantalla scrolleo
        scrollUp(charH(), BG_COLOR);
        cursorY -= charH();
    }
}

void consolePutChar(char c, uint32_t color) {
    if (c == '\n') { consoleNewline(); return; }
    if (c == '\b') { consoleBackspace(); return; }
    if (cursorX + charW() > getScreenWidth())      // si no entra en esta linea hago una nueva
        consoleNewline();
    drawRect(BG_COLOR, cursorX, cursorY, charW(), charH());   // borro lo que habia
    drawChar(c, color, cursorX, cursorY, scale);                //escribo el caracter
    cursorX += charW();
}

void consoleBackspace(void) {
    if (cursorX == 0) return;
    cursorX -= charW();
    drawRect(BG_COLOR, cursorX, cursorY, charW(), charH());
}

void consolePrint(const char * str, uint32_t color) {
    for (int i = 0; str[i] != 0; i++)
        consolePutChar(str[i], color);
}

void consoleClear(void) {
    drawRect(BG_COLOR, 0, 0, getScreenWidth(), getScreenHeight());
    cursorX = 0;
    cursorY = 0;
}

void consoleSetScale(uint64_t newScale) {
    if (newScale < 1 || newScale > 4) return;
    scale = newScale;
    consoleClear();
}

void consolePrintBase(uint64_t value, uint32_t base, uint32_t color) {
    char buffer[65];
    uintToBase(value, buffer, base);
    consolePrint(buffer, color);
}

void consolePrintDec(uint64_t value, uint32_t color) { 
    consolePrintBase(value, 10, color); 
}
void consolePrintHex(uint64_t value, uint32_t color) { 
    consolePrintBase(value, 16, color); 
}