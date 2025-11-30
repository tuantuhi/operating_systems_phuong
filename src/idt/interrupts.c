// src/interrupts.c
#include "idt/interrupts.h"
#include "idt/ports.h"
#include "idt/timer.h"
#include "lib/std.h"
#include "drivers/keyboard.h"

// Forward declaration theo kiểu mới
void timer_handler(registers_t* regs);

// Main interrupt handler and dispatcher
void interrupt_handler(registers_t* regs)
{
    // Hardware interrupt (IRQ)
    if (regs->int_no >= 32 && regs->int_no <= 47)
    {
        if (regs->int_no == 32)
        {
            timer_handler(regs);
        }

        if (regs->int_no == 33)
        {
            keyboard_handler(regs);
        }

        // EOI cho PIC
        port_byte_out(0x20, 0x20);
        if (regs->int_no >= 40)
        {
            port_byte_out(0xA0, 0x20);
        }
    }
    else
    {
        char int_str[10];
        std_print("Received exception: ");
        itoa(regs->int_no, int_str);
        std_print(int_str);
        std_print("\nCPU Halted.\n");
        for (;;)
            ;
    }
}
