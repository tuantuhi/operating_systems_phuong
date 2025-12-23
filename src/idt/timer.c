#include "idt/timer.h"
#include "idt/interrupts.h"
#include "idt/ports.h"
#include "process/preemptive.h"
#include "lib/std.h"

volatile uint32_t tick = 0;

static inline void pic_clear_mask(uint8_t irq_line)
{
    uint16_t port;
    uint8_t value;

    if (irq_line < 8) {
        port = 0x21;
    } else {
        port = 0xA1;
        irq_line -= 8;
    }

    value = port_byte_in(port);
    value &= (uint8_t)~(1 << irq_line);
    port_byte_out(port, value);
}

registers_t* timer_handler(registers_t* regs)
{
    tick++;
    regs = preemptive_on_tick(regs);
    return regs;
}


void init_timer(uint32_t frequency)
{
    if (frequency == 0) frequency = 100;

    uint32_t divisor = 1193180 / frequency;

    // PIT: channel 0, lobyte/hibyte, mode 3 square wave
    port_byte_out(0x43, 0x36);

    uint8_t low  = (uint8_t)(divisor & 0xFF);
    uint8_t high = (uint8_t)((divisor >> 8) & 0xFF);

    port_byte_out(0x40, low);
    port_byte_out(0x40, high);

    // Make sure IRQ0 is unmasked
    pic_clear_mask(0);
}
