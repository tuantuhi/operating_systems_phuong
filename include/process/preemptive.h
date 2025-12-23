// preemptive.h
#ifndef PREEMPTIVE_H
#define PREEMPTIVE_H

#include <stdint.h>
#include "idt/interrupts.h"
#include "process/process.h"

// ================= SCHEDULER MODES =================

typedef enum
{
    SCHED_MODE_PREEMPTIVE = 0,  // Round-robin time-slice
    SCHED_MODE_REALTIME   = 1,  // Real-time (RMS/EDF/custom) with RR fallback
} sched_mode_t;

typedef enum
{
    RT_ALGO_RMS    = 0, // Rate Monotonic Scheduling
    RT_ALGO_EDF    = 1, // Earliest Deadline First
    RT_ALGO_CUSTOM = 2,
} rt_algo_t;

// Custom selector: return the PCB you want to run next.
// NOTE: The scheduler will ignore NULL returns.
typedef pcb_t* (*rt_selector_fn)(pcb_t* head, pcb_t* current, uint32_t now_ticks);

// Initialize scheduler with the time-slice in PIT ticks (used for RR / fallback)
void preemptive_init(uint32_t slice_ticks);

// Called from the timer interrupt on every tick
registers_t* preemptive_on_tick(registers_t* regs);


// ================= OPTIONAL CONTROL API =================

// Force scheduler mode (if you set REALTIME, RT state is (re)armed immediately)
void         scheduler_set_mode(sched_mode_t mode);
sched_mode_t scheduler_get_mode(void);

// Auto-switch from PREEMPTIVE -> REALTIME when global_ticks >= start_tick.
// Use 0 to switch immediately, or 0xFFFFFFFF to never auto-switch.
void scheduler_set_rt_start_tick(uint32_t start_tick);

// Choose RT algorithm (default RMS). If CUSTOM, also set a selector.
void rt_set_algorithm(rt_algo_t algo);
void rt_set_custom_selector(rt_selector_fn fn);

// Read current scheduler tick counter
uint32_t scheduler_get_ticks(void);

#endif // PREEMPTIVE_H
