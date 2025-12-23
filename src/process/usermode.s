bits 32
global enter_user_mode

; void enter_user_mode(uint32_t entry, uint32_t stack)
enter_user_mode:
    mov eax, [esp + 4]   ; entry point
    mov ebx, [esp + 8]   ; user stack pointer

    cli

    ; tải user data segment 0x23
    mov ax, 0x23
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; chuẩn bị stack cho iret sang ring 3
    push dword 0x23      ; ss
    push dword ebx       ; esp

    pushfd
    pop ecx
    or ecx, 0x200        ; set IF
    push ecx

    push dword 0x1B      ; cs user code
    push dword eax       ; eip

    iretd
