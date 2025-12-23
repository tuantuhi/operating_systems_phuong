; interrupt_stubs.s
bits 32

extern interrupt_handler

; --- For interrupts/exceptions WITHOUT error code ---
%macro ISR_NOERRCODE 1
    global isr%1
isr%1:
    cli
    push dword 0          ; fake error code
    push dword %1         ; int number
    jmp isr_common_stub
%endmacro

; --- For interrupts/exceptions WITH error code (CPU already pushed error code) ---
%macro ISR_ERRCODE 1
    global isr%1
isr%1:
    cli
    push dword %1         ; int number (errcode already on stack)
    jmp isr_common_stub
%endmacro


; ================= CPU EXCEPTIONS 0..31 =================
ISR_NOERRCODE 0
ISR_NOERRCODE 1
ISR_NOERRCODE 2
ISR_NOERRCODE 3
ISR_NOERRCODE 4
ISR_NOERRCODE 5
ISR_NOERRCODE 6
ISR_NOERRCODE 7
ISR_ERRCODE   8
ISR_NOERRCODE 9
ISR_ERRCODE   10
ISR_ERRCODE   11
ISR_ERRCODE   12
ISR_ERRCODE   13
ISR_ERRCODE   14
ISR_NOERRCODE 15
ISR_NOERRCODE 16
ISR_ERRCODE   17          ; FIX: #AC (Alignment Check) HAS error code
ISR_NOERRCODE 18
ISR_NOERRCODE 19
ISR_NOERRCODE 20
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_ERRCODE   30
ISR_NOERRCODE 31

; ================= PIC IRQs after remap: 32..47 =================
ISR_NOERRCODE 32          ; IRQ0 Timer
ISR_NOERRCODE 33          ; IRQ1 Keyboard
ISR_NOERRCODE 34
ISR_NOERRCODE 35
ISR_NOERRCODE 36
ISR_NOERRCODE 37
ISR_NOERRCODE 38
ISR_NOERRCODE 39          ; IRQ7 (spurious possible)
ISR_NOERRCODE 40
ISR_NOERRCODE 41
ISR_NOERRCODE 42
ISR_NOERRCODE 43
ISR_NOERRCODE 44
ISR_NOERRCODE 45
ISR_NOERRCODE 46
ISR_NOERRCODE 47          ; IRQ15 (spurious possible)


; ================= Common stub =================
isr_common_stub:
    pusha

    ; save DS safely (zero-extend)
    xor eax, eax
    mov ax, ds
    push eax

    ; switch to kernel data segment
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; pass pointer to registers_t
    mov eax, esp
    push eax
    call interrupt_handler
    add esp, 4

    ; IMPORTANT: interrupt_handler returns registers_t* in EAX
    mov esp, eax

    ; restore segments
    pop ebx
    mov ds, bx
    mov es, bx
    mov fs, bx
    mov gs, bx

    popa
    add esp, 8              ; pop [int_no, err_code]
    iret


global idt_flush
idt_flush:
    mov eax, [esp+4]
    lidt [eax]
    ret
