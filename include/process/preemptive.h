// preemptive.h
#ifndef PREEMPTIVE_H
#define PREEMPTIVE_H

#include <stdint.h>
#include "idt/interrupts.h"

// Initialize preemptive scheduler with the time-slice in PIT ticks
void preemptive_init(uint32_t slice_ticks);

// Called from the timer interrupt on every tick
void preemptive_on_tick(registers_t* regs);

#endif // PREEMPTIVE_H
