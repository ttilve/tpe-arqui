GLOBAL _cli
GLOBAL _sti
GLOBAL _hlt
GLOBAL picMasterMask
GLOBAL picSlaveMask
GLOBAL _irq00Handler
GLOBAL _irq01Handler

GLOBAL _syscallHandler
GLOBAL _exception0Handler
GLOBAL _exception6Handler
EXTERN syscallDispatcher
EXTERN targetHash

EXTERN irqDispatcher
EXTERN exceptionDispatcher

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
	mov rsi, rsp 		 ; segundo argumento: el tope de la pila (de los registros guardados)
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

; int 80h: syscalls
; entrada: rax = numero de syscall: rdi, rsi, rdx, r10, r8 = argumentos
; salida:  rax = valor de retorno
_syscallHandler:
	cmp rax, 13             ; get_hash: camino corto (el cracker la llama millones de veces)
	je .getHash
	pushState
	mov rcx, r10            ; 4to argumento: Linux lo pasa en r10, C lo espera en rcx
	mov r9, rax             ; 6to argumento de syscallDispatcher: el numero de syscall
	call syscallDispatcher
	mov [rsp + 14*8], rax   ; piso el rax guardado con el valor de retorno
	popState
	iretq

.getHash:
	mov rax, [targetHash]   ; devuelvo el hash directo, sin guardar registros ni pasar por C
	iretq                   ; solo cambia rax: el resto de los registros queda igual

; Handler generico de excepciones
; El %1 es el numero que le pasamos (0 o 6)
%macro exceptionHandler 1
	pushState 				; Guarda los 15 registros en la pila 
	mov rdi, %1 			; rdi = que excepcion fue
	mov rsi, rsp 			; rsi = tope de la pila (registros guardados)
	call exceptionDispatcher

	popState    ; restaura los registros
	iretq       ; lee el RIP y RSP que cambiamos y salta a la shell

%endmacro		

; Excepcion 0: division por cero
_exception0Handler:
	exceptionHandler 0 ; Usa la macro que escribi arriba	 

; Excepcion 6: codigo de operacion invalido
_exception6Handler:
	exceptionHandler 6