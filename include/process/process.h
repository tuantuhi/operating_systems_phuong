#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>

// ================= CPU STATE =================
typedef struct
{
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t eip, cs, eflags;
} cpu_state_t;

// ================= PROCESS STATE =================
typedef enum
{
    NEW,
    READY,
    RUNNING,
    WAITING,
    TERMINATED,
} process_state_e;

// ================= PCB =================
typedef struct pcb
{
    process_state_e process_state;
    cpu_state_t     cpu_state;
    uint32_t        pid;

    // ================= USER/KERNEL =================
    uint8_t  is_user;       // 0 = kernel, 1 = user

    // ================= MEMORY QUOTA =================
    uint32_t max_frames;
    uint32_t used_frames;

    // ================= REAL TIME (RMS) =================
    uint8_t  is_rt;
    uint32_t period;
    uint32_t wcet;
    uint32_t remaining;
    uint32_t next_release;

    struct pcb* next;
} pcb_t;

// ================= API =================
void process_init();
pcb_t* create_process(void (*entry_point)());

// Tạo kernel task
pcb_t* create_kernel_process(void (*entry)());

// Tạo user real-time process
pcb_t* create_user_rt_process(void (*entry)(),
                              uint32_t max_frames,
                              uint32_t period,
                              uint32_t wcet);

// Scheduler dùng lại
pcb_t* process_get_ready_queue(void);
void   process_set_ready_queue(pcb_t* head);

extern pcb_t* current_process;
pcb_t* process_get_current(void);
void   process_set_current(pcb_t* p);

// Kernel stack top (esp0) used by TSS when entering from ring3.
uint32_t process_get_kstack_top(pcb_t* p);

#endif
