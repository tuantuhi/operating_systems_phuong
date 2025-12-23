; boot/boot.s
bits 32

section .multiboot
    dd 0x1BADB002
    dd 0x00
    dd -(0x1BADB002 + 0x00)

section .bss
align 16
stack_bottom:
    resb 16384          ; 16KB stack
stack_top:

section .text
global _start
extern kmain

_start:
    cli
    mov esp, stack_top
    xor ebp, ebp
    call kmain

.hang:
    cli
    hlt
    jmp .hang
