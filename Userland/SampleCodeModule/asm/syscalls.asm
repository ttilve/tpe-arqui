section .text

; genera un wrapper: pone el numero en rax, pasa el 4to argumento
; de rcx (convencion de C) a r10 (convencion de syscalls) y hace int 80h
%macro SYSCALL_WRAPPER 2
GLOBAL %1
%1:
	mov rax, %2
	mov r10, rcx
	int 80h
	ret
%endmacro

SYSCALL_WRAPPER sys_read,          0
SYSCALL_WRAPPER sys_write,         1
SYSCALL_WRAPPER sys_get_time,      2
SYSCALL_WRAPPER sys_get_ticks,     3
SYSCALL_WRAPPER sys_sleep,         4
SYSCALL_WRAPPER sys_clear_screen,  5
SYSCALL_WRAPPER sys_set_font_size, 6
SYSCALL_WRAPPER sys_draw_rect,     7
SYSCALL_WRAPPER sys_screen_info,   8
SYSCALL_WRAPPER sys_key_state,     9
SYSCALL_WRAPPER sys_beep,          10
SYSCALL_WRAPPER sys_get_registers, 11
SYSCALL_WRAPPER sys_set_hash,      12
SYSCALL_WRAPPER sys_get_hash,      13
SYSCALL_WRAPPER sys_draw_text,     14
SYSCALL_WRAPPER sys_get_hash_slow, 15
SYSCALL_WRAPPER sys_rdtsc,         16
