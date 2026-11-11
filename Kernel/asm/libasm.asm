GLOBAL cpuVendor
GLOBAL inb
GLOBAL outb
GLOBAL readTsc

section .text
	
cpuVendor:
	push rbp
	mov rbp, rsp

	push rbx

	mov rax, 0
	cpuid


	mov [rdi], ebx
	mov [rdi + 4], edx
	mov [rdi + 8], ecx

	mov byte [rdi+13], 0

	mov rax, rdi

	pop rbx

	mov rsp, rbp
	pop rbp
	ret


inb:
	mov dx, di          
	in al, dx           
	movzx eax, al       
	ret

outb:
	mov dx, di
	mov al, sil        
	out dx, al
	ret

; Devuelve el contador de ciclos de la CPU (Time Stamp Counter)
; rdtsc lo deja partido en dos: la mitad alta en edx y la baja en eax
readTsc:
	rdtsc
	shl rdx, 32      ; muevo la mitad alta a su lugar
	or rax, rdx      ; y la junto con la baja en rax (valor de retorno)
	ret
