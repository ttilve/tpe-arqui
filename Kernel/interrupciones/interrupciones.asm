GLOBAL _cli
GLOBAL _sti
GLOBAL _hlt
GLOBAL picMasterMask
GLOBAL picSlaveMask
GLOBAL _irq00Handler
GLOBAL _irq01Handler

EXTERN irqDispatcher

SECTION .text

; guardo los 15 registros de uso general
%macro pushState 0
	push rax
	push rbx
	push rcx
	push rdx
	push rbp
	push rdi
	push rsi
	push r8
	push r9
	push r10
	push r11
	push r12
	push r13
	push r14
	push r15
%endmacro

; los restauro en orden inverso
%macro popState 0
	pop r15
	pop r14
	pop r13
	pop r12
	pop r11
	pop r10
	pop r9
	pop r8
	pop rsi
	pop rdi
	pop rbp
	pop rdx
	pop rcx
	pop rbx
	pop rax
%endmacro

; handler generico para las IRQ del PIC maestro
; %1 = número de IRQ
%macro irqHandlerMaster 1
	pushState

	mov rdi, %1          ; primer argumento de irqDispatcher: numero de IRQ
	call irqDispatcher

	mov al, 20h        
	out 20h, al

	popState
	iretq               
%endmacro

_cli:
	cli
	ret

_sti:
	sti
	ret

_hlt:
	sti
	hlt                  ; duermo la CPU hasta la proxima interrupcion
	ret

; picMasterMask(uint8_t mask)
picMasterMask:
	mov al, dil          
	out 21h, al
	ret

; picSlaveMask(uint8_t mask)
picSlaveMask:
	mov al, dil
	out 0A1h, al
	ret

; IRQ0: timer
_irq00Handler:
	irqHandlerMaster 0

; IRQ1: teclado
_irq01Handler:
	irqHandlerMaster 1