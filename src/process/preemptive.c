// preemptive.c
#include "process/preemptive.h"
#include "process/process.h"
#include "lib/std.h"

// Lấy ready_queue từ process.c
extern pcb_t* process_get_ready_queue(void);
extern void   process_set_ready_queue(pcb_t* head);

// Cấu hình preemptive
static uint32_t g_slice_ticks     = 1;   // số tick mỗi time slice
static uint32_t g_ticks_in_slice  = 0;   // tick đã dùng trong slice hiện tại
static uint32_t g_global_ticks    = 0;   // tổng số tick kể từ khi bật timer

// Thống kê số tick mỗi pid trong từng cửa sổ 100 tick
#define MAX_TRACKED_PID 32
static uint32_t g_pid_ticks[MAX_TRACKED_PID];
static uint32_t g_window_ticks = 0;      // tick trong cửa sổ hiện tại
static uint32_t g_window_index = 0;      // cửa sổ thứ mấy (0,1,2,...)

// Helper: kiểm tra accessors có tồn tại không
static inline int accessors_available(void) {
    return (process_get_ready_queue() != 0);
}

// Map pid -> ký hiệu tiến trình cho dễ đọc (A,B,C)
static char pid_name(uint32_t pid) {
    if (pid == 1) return 'A';
    if (pid == 2) return 'B';
    if (pid == 3) return 'C';
    return '?';
}

// Chuyển từ registers (C handler) sang cpu_state (pcb)
static void save_from_regs_to_cpu_state(cpu_state_t* dst, registers_t* src)
{
    dst->edi    = src->edi;
    dst->esi    = src->esi;
    dst->ebp    = src->ebp;
    dst->esp    = src->esp;
    dst->ebx    = src->ebx;
    dst->edx    = src->edx;
    dst->ecx    = src->ecx;
    dst->eax    = src->eax;
    dst->eip    = src->eip;
    dst->cs     = src->cs;
    dst->eflags = src->eflags;
}

// Ngược lại: từ cpu_state trong pcb sang registers_t trên stack
static void load_from_cpu_state_to_regs(const cpu_state_t* src, registers_t* dst)
{
    dst->edi    = src->edi;
    dst->esi    = src->esi;
    dst->ebp    = src->ebp;
    dst->esp    = src->esp;
    dst->ebx    = src->ebx;
    dst->edx    = src->edx;
    dst->ecx    = src->ecx;
    dst->eax    = src->eax;
    dst->eip    = src->eip;
    dst->cs     = src->cs;
    dst->eflags = src->eflags;
}

// In thống kê cho một cửa sổ 100 tick và reset bộ đếm
static void report_and_reset_window(pcb_t* current_head)
{
    char buf[16];

    g_window_index++;

    std_print("\n=== Window ");
    itoa(g_window_index, buf);
    std_print(buf);
    std_print(" (100 ticks) ===\n");

    if (!current_head)
        return;

    // Duyệt vòng tròn ready_queue một vòng
    pcb_t* p     = current_head;
    pcb_t* start = current_head;
    do {
        uint32_t pid = p->pid;
        if (pid < MAX_TRACKED_PID) {
            uint32_t t = g_pid_ticks[pid];

            std_print("  Task ");
            char name = pid_name(pid);
            char name_str[2] = { name, '\0' };
            std_print(name_str);
            std_print(" (pid ");
            itoa(pid, buf);
            std_print(buf);
            std_print("): ");

            itoa(t, buf);
            std_print(buf);
            std_print(" ticks\n");

            g_pid_ticks[pid] = 0; // reset cho cửa sổ tiếp theo
        }
        p = p->next;
    } while (p != start);

    std_print("===========================\n");
}

// Khởi tạo preemptive với độ dài time slice (tính bằng tick)
void preemptive_init(uint32_t slice_ticks)
{
    if (slice_ticks == 0) slice_ticks = 1;

    g_slice_ticks     = slice_ticks;
    g_ticks_in_slice  = 0;
    g_global_ticks    = 0;
    g_window_ticks    = 0;
    g_window_index    = 0;

    for (uint32_t i = 0; i < MAX_TRACKED_PID; ++i) {
        g_pid_ticks[i] = 0;
    }

    char buf[16];
    std_print("Preemptive scheduler started, slice = ");
    itoa(g_slice_ticks, buf);
    std_print(buf);
    std_print(" ticks\n");
}

// Hàm được gọi mỗi tick từ timer interrupt
void preemptive_on_tick(registers_t* regs)
{
    if (!accessors_available()) {
        return;
    }

    pcb_t* current = process_get_ready_queue();
    if (!current) {
        return;
    }

    // Tick này thuộc về process hiện tại
    g_global_ticks++;
    g_window_ticks++;
    g_ticks_in_slice++;

    uint32_t pid = current->pid;
    if (pid < MAX_TRACKED_PID) {
        g_pid_ticks[pid]++;
    }

    // Mỗi 100 tick, in thống kê A/B/C đã chạy bao nhiêu tick
    if (g_window_ticks >= 100) {
        report_and_reset_window(current);
        g_window_ticks = 0;
    }

    // Nếu chưa hết time slice thì tiếp tục chạy process hiện tại
    if (g_ticks_in_slice < g_slice_ticks) {
        return;
    }

    // Hết time slice → chuẩn bị context switch
    g_ticks_in_slice = 0;

    // Lưu context của current vào pcb
    save_from_regs_to_cpu_state(&current->cpu_state, regs);
    current->process_state = READY;

    // Chọn process READY tiếp theo trong vòng tròn
    pcb_t*   next  = current->next;
    uint32_t guard = 0;

    while (next->process_state != READY && guard < 32) {
        next = next->next;
        guard++;
        if (next == current) {
            // Không còn ai khác READY → tiếp tục current
            current->process_state = RUNNING;
            load_from_cpu_state_to_regs(&current->cpu_state, regs);
            return;
        }
    }

    // Đánh dấu next là RUNNING, load context
    next->process_state = RUNNING;
    load_from_cpu_state_to_regs(&next->cpu_state, regs);

    // Đưa head của ready_queue về next (process mới chạy)
    process_set_ready_queue(next);

    // In log context switch theo cửa sổ 100 tick đầu tiên
    if (g_global_ticks <= 100) {
        char     buf[16];
        uint32_t slice_end   = g_global_ticks;
        uint32_t slice_start = g_global_ticks - g_slice_ticks;

        // Ví dụ: CTX A->B 0..10
        char name_cur[2]  = { pid_name(current->pid), '\0' };
        char name_next[2] = { pid_name(next->pid), '\0' };

        std_print("CTX ");
        std_print(name_cur);
        std_print("->");
        std_print(name_next);
        std_print(" ");

        itoa(slice_start, buf);
        std_print(buf);
        std_print("..");
        itoa(slice_end, buf);
        std_print(buf);
        std_print("\n");
    }
}
