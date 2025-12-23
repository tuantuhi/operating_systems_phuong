#include <stdint.h>

#include "gdt/gdt.h"
#include "idt/idt.h"
#include "idt/pic.h"
#include "idt/timer.h"

#include "lib/std.h"

#include "memory/kheap.h"
#include "memory/paging.h"
#include "memory/frame.h"

#include "gdt/tss.h"
#include "process/process.h"
#include "process/preemptive.h"
#include "drivers/keyboard.h"

/* ================= RAW PORT I/O (no dependency) ================= */
static inline uint8_t io_inb(uint16_t port)
{
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void io_outb(uint16_t port, uint8_t val)
{
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* ================= SERIAL (COM1) ================= */
#define COM1 0x3F8

static inline int serial_can_tx(void)
{
    return (io_inb(COM1 + 5) & 0x20) != 0;
}

static void serial_putc(char c)
{
    while (!serial_can_tx()) { }
    io_outb(COM1, (uint8_t)c);
}

static void serial_print(const char* s)
{
    while (*s) serial_putc(*s++);
}

static void serial_init(void)
{
    io_outb(COM1 + 1, 0x00);
    io_outb(COM1 + 3, 0x80);
    io_outb(COM1 + 0, 0x03);
    io_outb(COM1 + 1, 0x00);
    io_outb(COM1 + 3, 0x03);
    io_outb(COM1 + 2, 0xC7);
    io_outb(COM1 + 4, 0x0B);
}

/* Log ra cả VGA + Serial */
#define KLOG_STR(s) do { std_print("%s", (s)); serial_print((s)); } while (0)

/* ================= TASKS ================= */
static const char SPIN[4] = { '|', '/', '-', '\\' };

static void taskA(void)
{
    uint32_t cnt = 0;
    uint32_t s = 0;

    // label 1 lần
    std_puts_at(0, 0, "KERNEL ", 0x0A);  // xanh lá
    for (;;)
    {
        std_put_at(7, 0, SPIN[s++ & 3], 0x0A);
        std_put_uint_at(10, 0, ++cnt, 0x0A, 10);     // width 10
        for (volatile unsigned int i = 0; i < 200000; ++i) {}
    }
}

static void taskB(void)
{
    uint32_t cnt = 0;
    uint32_t s = 0;

    std_puts_at(0, 1, "U1     ", 0x0F); // trắng
    for (;;)
    {
        std_put_at(7, 1, SPIN[s++ & 3], 0x0F);
        std_put_uint_at(10, 1, ++cnt, 0x0F, 10);
        for (volatile unsigned int i = 0; i < 200000; ++i) {}
    }
}

static void taskC(void)
{
    uint32_t cnt = 0;
    uint32_t s = 0;

    std_puts_at(0, 2, "U2     ", 0x0E); // vàng
    for (;;)
    {
        std_put_at(7, 2, SPIN[s++ & 3], 0x0E);
        std_put_uint_at(10, 2, ++cnt, 0x0E, 10);
        for (volatile unsigned int i = 0; i < 200000; ++i) {}
    }
}

/* ================= START FIRST TASK (NO saving kmain regs!) ================= */
static void start_first_task(void) __attribute__((noreturn));

static void start_first_task(void)
{
    pcb_t* first = process_get_ready_queue();
    if (!first) {
        for(;;) __asm__ volatile("cli; hlt");
    }

    /* mark running + set current */
    first->process_state = RUNNING;
    process_set_current(first);

    /* for ring3 interrupts */
    set_kernel_stack(process_get_kstack_top(first));

    uint32_t esp = first->cpu_state.esp;

    __asm__ volatile(
        "movl %0, %%esp\n"
        "popl %%ebx\n"          /* ds (pushed as dword) */
        "movw %%bx, %%ds\n"
        "movw %%bx, %%es\n"
        "movw %%bx, %%fs\n"
        "movw %%bx, %%gs\n"
        "popal\n"
        "addl $8, %%esp\n"      /* drop int_no, err_code */
        "iret\n"
        :
        : "r"(esp)
        : "memory"
    );

    __builtin_unreachable();
}

void kmain(void)
{
    serial_init();

    std_clear_screen();
    KLOG_STR("Kernel Started.\n");

    init_gdt();
    KLOG_STR("GDT Initialized.\n");

    remap_pic();
    KLOG_STR("PIC Remapped.\n");

    init_idt();
    KLOG_STR("IDT Initialized.\n");

    /* ========== MEMORY ========== */
    KLOG_STR("Before paging...\n");
    init_paging(64 * 1024 * 1024);
    KLOG_STR("Paging Initialized.\n");

    KLOG_STR("Before kheap...\n");
    kheap_init(0x00800000, 0x00400000);
    KLOG_STR("Kheap Initialized at 0x00800000 size 0x00400000.\n");

    /* ========== PROCESSES ========== */
    process_init();

    create_kernel_process(taskA);

    extern uint32_t nframes;
    extern uint32_t kernel_limit;

    uint32_t user_total = nframes - kernel_limit;
    uint32_t quota_each = user_total / 2;

    std_print("Frames: total=%u, kernel_limit=%u, user_total=%u, quota_each=%u\n",
              nframes, kernel_limit, user_total, quota_each);

    create_user_rt_process(taskB, quota_each, 20, 5);
    create_user_rt_process(taskC, quota_each, 30, 5);

    init_keyboard();
    KLOG_STR("Keyboard Initialized.\n");

    install_tss();
    KLOG_STR("TSS Installed.\n");

    preemptive_init(1);
    rt_set_algorithm(RT_ALGO_RMS);
    scheduler_set_mode(SCHED_MODE_REALTIME);
    KLOG_STR("Scheduler: REALTIME (RMS) started, fallback RR slice=1\n");

    init_timer(100);
    KLOG_STR("PIT Initialized at 100 Hz.\n");

    /* IMPORTANT:
       KHÔNG sti ở đây.
       iret vào task đầu sẽ restore EFLAGS=0x202 (IF=1) */
    KLOG_STR("Jumping to first task via iret...\n");
    start_first_task();
}
