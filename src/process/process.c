// src/process/process.c

#include "process/process.h"
#include "lib/define.h"
#include "lib/std.h"
#include "memory/frame.h"
#include "memory/paging.h"

#define MAX_PROCESSES 16

// --- GLOBAL VARIABLE DEFINITIONS ---
static pcb_t    pcb_table[MAX_PROCESSES];
static uint8_t  process_stacks[MAX_PROCESSES][4096]; // 4KB stack per process
static pcb_t*   ready_queue = NULL;
static uint32_t next_pid    = 1;

// Exported/global current (nơi khác có thể dùng)
pcb_t* current_process = NULL;

/* =========================
   Helpers
   ========================= */

static inline uint32_t* stack_top_for_slot(int slot)
{
    uintptr_t sp0 = (uintptr_t)(process_stacks[slot] + sizeof(process_stacks[slot]));
    sp0 &= ~(uintptr_t)0x3; // align 4 bytes
    return (uint32_t*)sp0;
}

static inline int slot_from_pcb(pcb_t* p)
{
    if (!p) return -1;
    intptr_t idx = (intptr_t)(p - pcb_table);
    if (idx < 0 || idx >= MAX_PROCESSES) return -1;
    return (int)idx;
}

/* =========================
   Public API: current
   ========================= */

// Scheduler phải dùng current_process thật sự (không dùng head)
pcb_t* process_get_current(void)
{
    return current_process;
}

void process_set_current(pcb_t* p)
{
    current_process = p;
}

/*
 * Kernel stack top (esp0) cho TSS:
 * - Vì pcb_t  chưa có field kstack_top, tính esp0 theo slot của pcb trong pcb_table.
 * - Scheduler sẽ gọi set_kernel_stack(process_get_kstack_top(next)).
 */
uint32_t process_get_kstack_top(pcb_t* p)
{
    int slot = slot_from_pcb(p);
    if (slot < 0) return 0;
    return (uint32_t)stack_top_for_slot(slot);
}

/* =========================
   Init
   ========================= */

void process_init()
{
    for (int i = 0; i < MAX_PROCESSES; i++)
        pcb_table[i].process_state = TERMINATED;

    ready_queue     = NULL;
    current_process = NULL;
    next_pid        = 1;
}


static void map_test_pages_for_process(pcb_t* p)
{
    if (!p) return;

    uint32_t base = p->is_user ? 0x00400000u : 0xC3000000u;
    base += (p->pid & 0xFFu) * 0x2000u; // 8KB / pid (2 pages)

    // Map 2 pages: "code/data" + "stack demo"
    map_page(base + 0x0000u, p->is_user ? 0 : 1, 1);
    map_page(base + 0x1000u, p->is_user ? 0 : 1, 1);

    if (p->used_frames + 2 <= p->max_frames)
        p->used_frames += 2;
}

/* =========================
   Core create_process
   ========================= */

// Tạo fake stack giống như stack khi đi qua isr_common_stub
pcb_t* create_process(void (*entry_point)())
{
    pcb_t* pcb  = NULL;
    int    slot = -1;

    // Find free slot
    for (int i = 0; i < MAX_PROCESSES; i++)
    {
        if (pcb_table[i].process_state == TERMINATED)
        {
            pcb  = &pcb_table[i];
            slot = i;
            break;
        }
    }

    if (!pcb)
    {
        std_print("All process slots are busy!\n");
        return NULL;
    }

    // Defaults
    pcb->pid           = next_pid++;
    pcb->process_state = READY;
    pcb->next          = NULL;

    pcb->is_user      = 0;
    pcb->max_frames   = 0;
    pcb->used_frames  = 0;

    pcb->is_rt        = 0;
    pcb->period       = 0;
    pcb->wcet         = 0;
    pcb->remaining    = 0;
    pcb->next_release = 0;

    // Stack top for this PCB slot
    uint32_t* sp = stack_top_for_slot(slot);

    // ---- Fake interrupt frame ----
    // 1) CPU pushes: eip, cs, eflags
    *(--sp) = 0x202;                 // eflags (IF=1)
    *(--sp) = 0x08;                  // cs kernel code
    *(--sp) = (uint32_t)entry_point; // eip

    // 2) stub pushes: int_no, err_code (thứ tự tùy stub của bạn; giữ như cũ)
    *(--sp) = 0; // err_code
    *(--sp) = 0; // int_no

    // 3) pusha: eax, ecx, edx, ebx, esp_dummy, ebp, esi, edi
    *(--sp) = 0; // eax
    *(--sp) = 0; // ecx
    *(--sp) = 0; // edx
    *(--sp) = 0; // ebx
    *(--sp) = 0; // esp_dummy
    *(--sp) = 0; // ebp
    *(--sp) = 0; // esi
    *(--sp) = 0; // edi

    // 4) ds pushed by common stub
    *(--sp) = 0x10; // ds kernel data

    // Save initial CPU state
    pcb->cpu_state.edi    = 0;
    pcb->cpu_state.esi    = 0;
    pcb->cpu_state.ebp    = 0;
    pcb->cpu_state.esp    = (uint32_t)sp;          // IMPORTANT
    pcb->cpu_state.ebx    = 0;
    pcb->cpu_state.edx    = 0;
    pcb->cpu_state.ecx    = 0;
    pcb->cpu_state.eax    = 0;
    pcb->cpu_state.eip    = (uint32_t)entry_point; // ref
    pcb->cpu_state.cs     = 0x08;
    pcb->cpu_state.eflags = 0x202;

    // Insert into circular ready queue
    if (ready_queue == NULL)
    {
        ready_queue    = pcb;
        pcb->next      = pcb;
        current_process = pcb; // init current = first process
    }
    else
    {
        pcb->next         = ready_queue->next;
        ready_queue->next = pcb;
        // Không tự đổi current ở đây (scheduler sẽ quyết)
    }

    return pcb;
}

/* =========================
   Ready queue access
   ========================= */

pcb_t* process_get_ready_queue(void)
{
    return ready_queue;
}

// CHỈ đổi head của queue, KHÔNG đổi current
void process_set_ready_queue(pcb_t* head)
{
    ready_queue = head;
}

/* =========================
   Kernel process
   ========================= */

pcb_t* create_kernel_process(void (*entry)())
{
    pcb_t* p = create_process(entry);
    if (!p) return NULL;

    p->is_user     = 0;
    p->max_frames  = kernel_limit;
    p->used_frames = 0;

    p->is_rt       = 0;

    map_test_pages_for_process(p);
    return p;
}

/* =========================
   User RT process (demo)
   ========================= */

pcb_t* create_user_rt_process(void (*entry)(),
                              uint32_t max_frames,
                              uint32_t period,
                              uint32_t wcet)
{
    pcb_t* p = create_process(entry);
    if (!p) return NULL;

    p->is_user     = 1;
    p->max_frames  = max_frames;
    p->used_frames = 0;

    p->is_rt        = 1;
    p->period       = period;
    p->wcet         = wcet;
    p->remaining    = 0;
    p->next_release = 0;

    // Map user stack (2 pages) from USER frame pool (2/3 memory).
    // Each user task gets a distinct stack range.
    uint32_t stack_top = 0xBFF00000u - (p->pid * 0x4000u); // 16KB gap per pid
    uint32_t stack_page1 = (stack_top - 0x1000u) & 0xFFFFF000u;
    uint32_t stack_page2 = (stack_top - 0x2000u) & 0xFFFFF000u;
    map_page(stack_page2, 0, 1);
    map_page(stack_page1, 0, 1);
    if (p->used_frames + 2 <= p->max_frames) p->used_frames += 2;

    // Rebuild initial stack frame for iret into ring3.
    // Layout expected by isr_common_stub restore:
    // [ds][pusha][int_no][err][EIP][CS][EFLAGS][ESP][SS]
    int slot = slot_from_pcb(p);
    uint32_t* sp = stack_top_for_slot(slot);

    // iret frame for privilege change: SS, ESP, EFLAGS, CS, EIP
    *(--sp) = 0x23;                 // SS (user data)
    *(--sp) = stack_top;            // ESP (user)
    *(--sp) = 0x202;                // EFLAGS (IF=1)
    *(--sp) = 0x1B;                 // CS (user code)
    *(--sp) = (uint32_t)entry;      // EIP

    // err_code, int_no
    *(--sp) = 0;
    *(--sp) = 0;

    // pusha
    *(--sp) = 0; // eax
    *(--sp) = 0; // ecx
    *(--sp) = 0; // edx
    *(--sp) = 0; // ebx
    *(--sp) = 0; // esp_dummy
    *(--sp) = 0; // ebp
    *(--sp) = 0; // esi
    *(--sp) = 0; // edi

    // ds saved by stub
    *(--sp) = 0x23;

    p->cpu_state.esp    = (uint32_t)sp;
    p->cpu_state.eip    = (uint32_t)entry;
    p->cpu_state.cs     = 0x1B;
    p->cpu_state.eflags = 0x202;

    map_test_pages_for_process(p);
    return p;
}
