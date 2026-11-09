GLOBAL divisionByZero
GLOBAL invalidOpcode

section .text

; Divide 10 por 0 con la instruccion div.
; Lo hacemos en asm para que el compilador de C no pueda optimizar ni sacar la division.
; La CPU no puede dividir por cero y salta a la excepcion 0 de la IDT.
divisionByZero:
    mov rax, 10     ; dividendo
    mov rcx, 0      ; divisor
    div rcx         ; rax / rcx (el divisor es 0, deberia saltar la excepcion)
    ret

; Ejecuta ud2: se supone que es una funcion que Intel define como siempre INVALIDA para probar estos casos
; La CPU no la reconoce y salta a la excepcion 6 de la IDT
invalidOpcode:
	ud2
	ret