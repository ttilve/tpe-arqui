GLOBAL _rdtsc

section .text

; Devuelve el contador de ciclos de la CPU (Time Stamp Counter)
; rdtsc lo deja partido en dos: la mitad alta en edx y la baja en eax
_rdtsc:
	rdtsc
	shl rdx, 32      ; muevo la mitad alta a su lugar
	or rax, rdx      ; y la junto con la baja en rax (valor de retorno)
	ret