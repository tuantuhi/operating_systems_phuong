// interrupts.h
#ifndef INTERRUPTS_H_
#define INTERRUPTS_H_

#include <stdint.h>

// Layout này khớp chính xác với interrupts.asm:
//  push err_code
//  push int_no
//  pusha          ; eax, ecx, edx, ebx, esp, ebp, esi, edi
//  push ds
//  ... CPU đã push: eip, cs, eflags
struct registers
{
    uint32_t ds;

    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;

    uint32_t int_no, err_code;

    uint32_t eip, cs, eflags;
};
typedef struct registers registers_t;

// C handler nhận con trỏ tới struct registers
void interrupt_handler(registers_t* regs);

#endif // INTERRUPTS_H_
