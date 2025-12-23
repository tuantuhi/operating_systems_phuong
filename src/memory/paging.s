bits 32
global loadPageDirectory
global enablePaging

; void loadPageDirectory(uint32_t phys_addr)
loadPageDirectory:
    mov eax, [esp + 4]      ; eax = phys_addr của page directory (tables_phys)
    mov cr3, eax
    ret

; void enablePaging(void)
enablePaging:
    mov eax, cr0
    or  eax, 0x80000000
    mov cr0, eax
    ret
