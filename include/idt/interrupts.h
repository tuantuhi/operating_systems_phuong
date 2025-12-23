// interrupts.h
#ifndef INTERRUPTS_H_
#define INTERRUPTS_H_

#include <stdint.h>

struct registers
{
    uint32_t ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags;
};
typedef struct registers registers_t;

// ĐỔI: interrupt_handler trả về registers_t* (stack frame sẽ restore)
registers_t* interrupt_handler(registers_t* regs);

#endif
