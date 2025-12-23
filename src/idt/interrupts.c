#include "idt/interrupts.h"
#include "idt/ports.h"
#include "idt/timer.h"
#include "lib/std.h"
#include "drivers/keyboard.h"

// timer_handler returns possibly switched registers_t*
registers_t* timer_handler(registers_t* regs);

static inline void pic_send_eoi(uint8_t int_no)
{
    // IRQs are mapped to 32..47
    // if it came from slave PIC (IRQ8..15 => int 40..47), EOI slave first
    if (int_no >= 40) {
        port_byte_out(0xA0, 0x20);
    }
    port_byte_out(0x20, 0x20);
}

registers_t* interrupt_handler(registers_t* regs)
{
    // ================= Hardware IRQs =================
    if (regs->int_no >= 32 && regs->int_no <= 47)
    {
        // Timer IRQ0
        if (regs->int_no == 32) {
            regs = timer_handler(regs);
        }
        // Keyboard IRQ1
        else if (regs->int_no == 33) {
            keyboard_handler(regs);
        }

        // Send EOI properly
        pic_send_eoi((uint8_t)regs->int_no);
        return regs;
    }

    // ================= CPU Exceptions 0..31 =================
    std_print("\n[EXCEPTION] int_no=%u err=%u\n", regs->int_no, regs->err_code);
    std_print("EIP=%x CS=%x EFLAGS=%x\n", regs->eip, regs->cs, regs->eflags);

    // Halt CPU
    for (;;)
        asm volatile("cli; hlt");

    return regs;
}
