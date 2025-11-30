// process.c

#include "process/process.h"
#include "lib/define.h"
#include "lib/std.h"

#define MAX_PROCESSES 16

// --- GLOBAL VARIABLE DEFINITIONS ---
static pcb_t    pcb_table[MAX_PROCESSES];
static uint8_t  process_stacks[MAX_PROCESSES][4096]; // 4KB stack per process
static pcb_t*   ready_queue = NULL;
static uint32_t next_pid    = 1;

// Dùng cho nơi khác nếu cần
pcb_t* current_process = NULL;

void process_init()
{
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        pcb_table[i].process_state = TERMINATED;
    }
    ready_queue     = NULL;
    current_process = NULL;
    next_pid        = 1;
}

// Tạo fake stack giống như stack khi đi qua isr_common_stub
void create_process(void (*entry_point)())
{
    pcb_t* pcb = NULL;

    // Tìm slot trống
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        if (pcb_table[i].process_state == TERMINATED)
        {
            pcb = &pcb_table[i];
            break;
        }
    }

    if (pcb == NULL)
    {
        std_print("All process slots are busy!\n");
        return;
    }

    pcb->pid = next_pid++;

    // Lấy đỉnh stack của process này
    uint32_t* sp = (uint32_t*)&process_stacks[pcb->pid - 1][4095];

    // --- Giả lập frame như khi CPU chuẩn bị iret từ interrupt ---

    // 1. Phần CPU auto push trên interrupt: eip, cs, eflags
    *(--sp) = 0x202;                 // eflags, bật IF
    *(--sp) = 0x08;                  // cs = kernel code segment
    *(--sp) = (uint32_t)entry_point; // eip = hàm taskA/B/C

    // 2. err_code và int_no do stub push
    *(--sp) = 0; // err_code
    *(--sp) = 0; // int_no (không quan trọng cho process mới)

    // 3. pusha: eax, ecx, edx, ebx, esp_dummy, ebp, esi, edi
    *(--sp) = 0; // eax
    *(--sp) = 0; // ecx
    *(--sp) = 0; // edx
    *(--sp) = 0; // ebx
    *(--sp) = 0; // esp_dummy
    *(--sp) = 0; // ebp
    *(--sp) = 0; // esi
    *(--sp) = 0; // edi

    // 4. ds được push thêm trong isr_common_stub
    *(--sp) = 0x10; // ds = kernel data segment

    // Lưu CPU state ban đầu của process
    pcb->cpu_state.edi    = 0;
    pcb->cpu_state.esi    = 0;
    pcb->cpu_state.ebp    = 0;
    pcb->cpu_state.esp    = (uint32_t)sp;           // rất quan trọng
    pcb->cpu_state.ebx    = 0;
    pcb->cpu_state.edx    = 0;
    pcb->cpu_state.ecx    = 0;
    pcb->cpu_state.eax    = 0;
    pcb->cpu_state.eip    = (uint32_t)entry_point; // để tham khảo
    pcb->cpu_state.cs     = 0x08;
    pcb->cpu_state.eflags = 0x202;

    pcb->process_state = READY;

    // Thêm vào vòng tròn ready_queue
    if (ready_queue == NULL)
    {
        ready_queue   = pcb;
        pcb->next     = pcb;
        current_process = pcb;
    }
    else
    {
        pcb->next         = ready_queue->next;
        ready_queue->next = pcb;
    }
}

// Getter setter cho preemptive.c dùng
pcb_t* process_get_ready_queue(void)
{
    return ready_queue;
}

void process_set_ready_queue(pcb_t* head)
{
    ready_queue = head;
    current_process = head;
}
