#include <stdint.h>
#include <string.h>
#include <lib.h>
#include <moduleLoader.h>
#include <console.h>
#include <videoDriver.h>
#include <keyboard.h>
#include <rtc.h>
#define WHITE 0x00FFFFFF

extern uint8_t text;
extern uint8_t rodata;
extern uint8_t data;
extern uint8_t bss;
extern uint8_t endOfKernelBinary;
extern uint8_t endOfKernel;

static const uint64_t PageSize = 0x1000;

static void * const sampleCodeModuleAddress = (void*)0x400000;
static void * const sampleDataModuleAddress = (void*)0x500000;

typedef int (*EntryPoint)();


void clearBSS(void * bssAddress, uint64_t bssSize)
{
	memset(bssAddress, 0, bssSize);
}

void * getStackBase()
{
	return (void*)(
		(uint64_t)&endOfKernel
		+ PageSize * 8				//The size of the stack itself, 32KiB
		- sizeof(uint64_t)			//Begin at the top of the stack
	);
}

void * initializeKernelBinary()
{

	char buffer[10];

	void * moduleAddresses[] = {
		sampleCodeModuleAddress,
		sampleDataModuleAddress
	};
	loadModules(&endOfKernelBinary, moduleAddresses);
	clearBSS(&bss, &endOfKernel - &bss);

	consoleClear();

	consolePrint("[x64BareBones]", WHITE);
	consoleNewline();

	consolePrint("CPU Vendor:", WHITE);
	consolePrint(cpuVendor(buffer), WHITE);
	consoleNewline();

	consolePrint("[Modules loaded]", WHITE);
	consoleNewline();
	consoleNewline();

	consolePrint("[Kernel's binary]", WHITE);
	consoleNewline();
	consolePrint("  text: 0x", WHITE);
	consolePrintHex((uint64_t)&text, WHITE);
	consoleNewline();
	consolePrint("  rodata: 0x", WHITE);
	consolePrintHex((uint64_t)&rodata, WHITE);
	consoleNewline();
	consolePrint("  data: 0x", WHITE);
	consolePrintHex((uint64_t)&data, WHITE);
	consoleNewline();
	consolePrint("  bss: 0x", WHITE);
	consolePrintHex((uint64_t)&bss, WHITE);
	consoleNewline();
	consoleNewline();

	return getStackBase();
}

int main()
{	
	
	consolePrint("[Kernel Main]", WHITE);
	consoleNewline();
	consolePrint("  Sample code module at 0x", WHITE);
	consolePrintHex((uint64_t)sampleCodeModuleAddress, WHITE);
	consoleNewline();
	consolePrint("  Calling the sample code module returned: ", WHITE);
	consolePrintHex(((EntryPoint)sampleCodeModuleAddress)(), WHITE);
	consoleNewline();
	consoleNewline();

	consolePrint("  Sample data module at 0x", WHITE);
	consolePrintHex((uint64_t)sampleDataModuleAddress, WHITE);
	consoleNewline();
	consolePrint("  Sample data module contents: ", WHITE);
	consolePrint((char*)sampleDataModuleAddress, WHITE);
	consoleNewline();

	consolePrint("[Finished]", WHITE);

	consoleNewline();

	rtc_time_t t;
	rtc_getTime(&t);
	consolePrint("Fecha y hora (UTC): ", WHITE);
	consolePrintDec(t.day, WHITE);
	consolePutChar('/', WHITE);
	consolePrintDec(t.month, WHITE);
	consolePutChar('/', WHITE);
	consolePrintDec(t.year, WHITE);
	consolePutChar(' ', WHITE);
	consolePrintDec(t.hours, WHITE);
	consolePutChar(':', WHITE);
	consolePrintDec(t.minutes, WHITE);
	consolePutChar(':', WHITE);
	consolePrintDec(t.seconds, WHITE);
	consoleNewline();

	load_idt();

	while (1) {
		_hlt();
		char c;
		while ((c = keyboard_getChar()) != 0)
			consolePutChar(c, WHITE);
	}
	return 0;
}	
