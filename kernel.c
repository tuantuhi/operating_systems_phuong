// kernel.c
#include "gdt/gdt.h"
#include "idt/idt.h"
#include "idt/pic.h"
#include "idt/timer.h"
#include "process/process.h"
#include "process/preemptive.h"
#include "lib/std.h"
#include "drivers/keyboard.h"


// Hai task demo để quan sát chuyển ngữ cảnh
// Hai task demo để quan sát chuyển ngữ cảnh
static void taskA(void)
{
    for (;;)
    {
        // Không in trực tiếp nữa, để nhìn log context switch cho rõ
        for (volatile unsigned int i = 0; i < 100000; ++i) {}
    }
}

static void taskB(void)
{
    for (;;)
    {
        for (volatile unsigned int i = 0; i < 100000; ++i) {}
    }
}

static void taskC(void)
{
    for (;;)
    {
        for (volatile unsigned int i = 0; i < 100000; ++i) {}
    }
}



void kmain()
{
    std_clear_screen();
    std_print("Kernel Started.\nThis is a very long line. Use for testing print function only. Please contact Phuong Tran\n");

    init_gdt();
    std_print("GDT Initialized.\n");

    remap_pic();
    std_print("PIC Remapped.\n");

    init_idt();

    // Quan trọng: khởi tạo hệ tiến trình và tạo hai tiến trình demo
    process_init();
    create_process(taskA);
    create_process(taskB);
    create_process(taskC); 

    // Bật timer và preemptive slice
    init_keyboard();
    init_timer(100);
    preemptive_init(10); // lát cắt 10 tick, cho mỗi lần chuyển đổi tiến trình 
    std_print("PIT Initialized at 100 Hz.\n");

    // Cho phép ngắt
    asm volatile("sti");

    // Vòng lặp idle
    for (;;)
    {
    }
}
