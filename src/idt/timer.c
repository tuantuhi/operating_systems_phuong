// timer.c
#include "idt/timer.h"
#include "idt/interrupts.h"
#include "idt/ports.h"
#include "process/preemptive.h"
#include "lib/std.h"

uint32_t tick = 0;

// IRQ0 handler
void timer_handler(registers_t* regs)
{
    tick++;

    // Gọi preemptive để cắt lát
    preemptive_on_tick(regs);

    // In mốc 100 tick cho dễ quan sát
     if ((tick % 100) == 0) {
         std_print("[tick %d]\n", tick);
     }
}

void init_timer(uint32_t frequency)
{
    uint32_t divisor = 1193180 / frequency;

    port_byte_out(0x43, 0x36);

    uint8_t low  = (uint8_t)(divisor & 0xFF);
    uint8_t high = (uint8_t)((divisor >> 8) & 0xFF);

    port_byte_out(0x40, low);
    port_byte_out(0x40, high);
}
