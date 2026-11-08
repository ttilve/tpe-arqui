#include <stdint.h>
#include <idtLoader.h>
#include <interrupciones.h>

#pragma pack(push)
#pragma pack(1)

typedef struct {
	uint16_t offset_l;      
	uint16_t selector;      
	uint8_t  cero;
	uint8_t  access;        
	uint16_t offset_m;      
	uint32_t offset_h;      
	uint32_t other_cero;
} DESCR_INT;
#pragma pack(pop)

#define ACS_INT 0x8E         
#define KERNEL_CODE_SEL 0x08 

static DESCR_INT * idt = (DESCR_INT *) 0;   

static void setup_IDT_entry(int index, uint64_t offset) {
	idt[index].selector   = KERNEL_CODE_SEL;
	idt[index].offset_l   = offset & 0xFFFF;
	idt[index].offset_m   = (offset >> 16) & 0xFFFF;
	idt[index].offset_h   = (offset >> 32) & 0xFFFFFFFF;
	idt[index].access     = ACS_INT;
	idt[index].cero       = 0;
	idt[index].other_cero = 0;
}

void load_idt(void) {
	_cli();                                       

	setup_IDT_entry(0x20, (uint64_t) &_irq00Handler);   

    picMasterMask(0xFC);    // 1111 1100: IRQ0 (timer) e IRQ1 (teclado) habilitadas   
	picSlaveMask(0xFF);     

    setup_IDT_entry(0x21, (uint64_t) &_irq01Handler);   // IRQ1 → teclado
	setup_IDT_entry(0x80, (uint64_t) &_syscallHandler);  // int 80h → syscalls
	setup_IDT_entry(0x00, (uint64_t) &_exception0Handler); // excepcion del 0 (dividir por 0)
	setup_IDT_entry(0x06, (uint64_t) &_exception6Handler); // excepcion del 6 (opcode invalido).

	_sti();
}