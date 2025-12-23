#include "process/preemptive.h"
#include "process/process.h"
#include "gdt/tss.h"

extern pcb_t* process_get_ready_queue(void);
extern void   process_set_ready_queue(pcb_t* head);

static uint32_t g_slice_ticks    = 1;
static uint32_t g_ticks_in_slice = 0;
static uint32_t g_global_ticks   = 0;

#define RT_START_NEVER 0xFFFFFFFFu

static sched_mode_t   g_mode         = SCHED_MODE_PREEMPTIVE;
static uint32_t       g_rt_start     = RT_START_NEVER;
static rt_algo_t      g_rt_algo      = RT_ALGO_RMS;
static rt_selector_fn g_rt_custom_fn = 0;

/* =========================
   Internal context switch
   ========================= */
static registers_t* sched_switch(pcb_t* current, pcb_t* next, registers_t* regs)
{
    if (!next || next == current) return regs;
    if (next->cpu_state.esp == 0) return regs;

    /* save current context */
    if (current) {
        current->cpu_state.esp = (uint32_t)regs;
        current->process_state = READY;
    }

    /* update kernel stack for ring3 -> ring0 interrupt entry */
    set_kernel_stack(process_get_kstack_top(next));

    /* mark next */
    next->process_state = RUNNING;

    /* rotate queue head + set current */
    process_set_ready_queue(next);
    process_set_current(next);

    /* IMPORTANT: do NOT print here (runs inside IRQ path) */

    return (registers_t*)next->cpu_state.esp;
}

/* =========================
   RT helpers
   ========================= */
static void rt_arm_on_enter(uint32_t now)
{
    pcb_t* head = process_get_ready_queue();
    if (!head) return;

    pcb_t* p = head;
    do {
        if (p->is_rt) {
            p->remaining    = 0;
            p->next_release = now;
        }
        p = p->next;
    } while (p && p != head);
}

static void rt_update_jobs(pcb_t* head, pcb_t* running, uint32_t now)
{
    if (!head) return;

    pcb_t* p = head;
    do {
        if (p->is_rt && p->period > 0 && p->wcet > 0) {

            /* release new job */
            if (p->remaining == 0 && now >= p->next_release) {
                p->remaining    = p->wcet;
                p->next_release = now + p->period; /* deadline D=T */
            }

            /* consume budget of ACTUAL running */
            if (p == running && p->remaining > 0) {
                p->remaining--;
            }

            /* deadline miss -> drop job (NO PRINT in IRQ) */
            if (p->remaining > 0 && now > p->next_release) {
                p->remaining = 0;
                p->next_release = now + p->period;
            }
        }

        p = p->next;
    } while (p && p != head);
}

static pcb_t* rt_pick_rms(pcb_t* head)
{
    pcb_t* best = 0;
    uint32_t best_period = 0xFFFFFFFFu;

    pcb_t* p = head;
    do {
        if (p->is_rt && p->remaining > 0) {
            if (p->period < best_period) {
                best_period = p->period;
                best = p;
            }
        }
        p = p->next;
    } while (p && p != head);

    return best;
}

static pcb_t* rt_pick_edf(pcb_t* head)
{
    pcb_t* best = 0;
    uint32_t best_deadline = 0xFFFFFFFFu;

    pcb_t* p = head;
    do {
        if (p->is_rt && p->remaining > 0) {
            if (p->next_release < best_deadline) {
                best_deadline = p->next_release;
                best = p;
            }
        }
        p = p->next;
    } while (p && p != head);

    return best;
}

static pcb_t* rt_pick_best(pcb_t* head, pcb_t* current, uint32_t now)
{
    if (!head) return 0;

    if (g_rt_algo == RT_ALGO_CUSTOM && g_rt_custom_fn) {
        pcb_t* pick = g_rt_custom_fn(head, current, now);
        if (pick) return pick;
    }

    if (g_rt_algo == RT_ALGO_EDF) return rt_pick_edf(head);
    (void)now;
    return rt_pick_rms(head);
}

/* =========================
   API
   ========================= */
void preemptive_init(uint32_t slice_ticks)
{
    if (slice_ticks == 0) slice_ticks = 1;

    g_slice_ticks    = slice_ticks;
    g_ticks_in_slice = 0;
    g_global_ticks   = 0;

    g_mode         = SCHED_MODE_PREEMPTIVE;
    g_rt_start     = RT_START_NEVER;
    g_rt_algo      = RT_ALGO_RMS;
    g_rt_custom_fn = 0;
}

void scheduler_set_mode(sched_mode_t mode)
{
    if (g_mode == mode) return;
    g_mode = mode;
    g_ticks_in_slice = 0;

    if (g_mode == SCHED_MODE_REALTIME) {
        rt_arm_on_enter(g_global_ticks);
    }
}

sched_mode_t scheduler_get_mode(void) { return g_mode; }
void scheduler_set_rt_start_tick(uint32_t t) { g_rt_start = t; }
void rt_set_algorithm(rt_algo_t a) { g_rt_algo = a; }
void rt_set_custom_selector(rt_selector_fn fn) { g_rt_custom_fn = fn; }
uint32_t scheduler_get_ticks(void) { return g_global_ticks; }

/* =========================
   Tick (called from timer IRQ)
   ========================= */
registers_t* preemptive_on_tick(registers_t* regs)
{
    pcb_t* head = process_get_ready_queue();
    if (!head) return regs;

    pcb_t* current = process_get_current();
    if (!current) current = head;

    g_global_ticks++;

    /* auto switch (NO PRINT in IRQ) */
    if (g_mode == SCHED_MODE_PREEMPTIVE &&
        g_rt_start != RT_START_NEVER &&
        g_global_ticks >= g_rt_start)
    {
        g_mode = SCHED_MODE_REALTIME;
        g_ticks_in_slice = 0;
        rt_arm_on_enter(g_global_ticks);
    }

    if (g_mode == SCHED_MODE_REALTIME)
    {
        rt_update_jobs(head, current, g_global_ticks);

        pcb_t* best = rt_pick_best(head, current, g_global_ticks);
        pcb_t* next = current;

        if (best) {
            next = best;
        } else {
            /* fallback RR */
            g_ticks_in_slice++;
            if (g_ticks_in_slice < g_slice_ticks) return regs;

            g_ticks_in_slice = 0;
            next = current->next ? current->next : current;
        }

        return sched_switch(current, next, regs);
    }

    /* RR preemptive */
    g_ticks_in_slice++;
    if (g_ticks_in_slice < g_slice_ticks) return regs;

    g_ticks_in_slice = 0;
    pcb_t* next = current->next ? current->next : current;

    return sched_switch(current, next, regs);
}
