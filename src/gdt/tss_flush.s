; src/gdt/tss_flush.s
bits 32
global tss_flush

tss_flush:
    mov ax, 0x28        ; selector TSS = GDT entry chứa TSS
    ltr ax              ; load task register
    ret
