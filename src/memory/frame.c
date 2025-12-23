#include "memory/frame.h"
#include "memory/paging.h"
#include "lib/std.h"

uint32_t kernel_limit;
uint32_t nframes; // mốc phân chia kernel và user
static uint32_t* frames;

#define INDEX_FROM_BIT(a)   ((a) / 32)
#define OFFSET_FROM_BIT(a)  ((a) % 32)

static void set_frame(uint32_t frame_addr) {
    uint32_t frame = frame_addr / PAGE_SIZE;
    frames[INDEX_FROM_BIT(frame)] |= (1u << OFFSET_FROM_BIT(frame));
}

static void clear_frame(uint32_t frame_addr) {
    uint32_t frame = frame_addr / PAGE_SIZE;
    frames[INDEX_FROM_BIT(frame)] &= ~(1u << OFFSET_FROM_BIT(frame));
}

static uint32_t test_frame(uint32_t frame_addr) {
    uint32_t frame = frame_addr / PAGE_SIZE;
    return frames[INDEX_FROM_BIT(frame)] & (1u << OFFSET_FROM_BIT(frame));
}

// tìm frame trống trong đoạn [start_frame, end_frame)
static uint32_t first_free_in_range(uint32_t start_frame, uint32_t end_frame) {
    for (uint32_t f = start_frame; f < end_frame; ++f) {
        if (!test_frame(f * PAGE_SIZE)) {
            return f;
        }
    }
    return 0xFFFFFFFF;
}

void init_frame_allocator(uint32_t total_mem)
{
    nframes = total_mem / PAGE_SIZE;
    kernel_limit = nframes / 3;

    uint32_t frames_size = INDEX_FROM_BIT(nframes) + 1;
    frames = (uint32_t*)0x500000;

    for (uint32_t i = 0; i < frames_size; ++i)
        frames[i] = 0;

    std_print("\n[MEM] TOTAL FRAMES : ");
    std_print_uint(nframes);

    std_print("\n[MEM] KERNEL FRAMES: ");
    std_print_uint(kernel_limit);

    std_print("\n[MEM] USER FRAMES  : ");
    std_print_uint(nframes - kernel_limit);
    std_print("\n");
}

void alloc_frame(uint32_t* page_entry, int is_kernel, int is_writeable) {
    // nếu trang đã có frame thì không cấp lại
    if (*page_entry & 0x1) {
        return;
    }

    uint32_t idx = is_kernel
        ? first_free_in_range(0, kernel_limit)        // frame cho kernel
        : first_free_in_range(kernel_limit, nframes); // frame cho user

    if (idx == 0xFFFFFFFF) {
        std_print("[MEM] OUT OF FRAMES! is_kernel=%d\n", is_kernel);
        for(;;) asm volatile("cli; hlt");
}


    set_frame(idx * PAGE_SIZE);

    // đặt địa chỉ frame vào page entry
    *page_entry = (idx << 12);
    *page_entry |= 0x1;          // present
    if (is_writeable) {
        *page_entry |= 0x2;      // ghi được
    }
    if (!is_kernel) {
        *page_entry |= 0x4;      // bit user
    }
}

void free_frame(uint32_t* page_entry) {
    uint32_t frame = *page_entry >> 12;
    clear_frame(frame * PAGE_SIZE);
    *page_entry = 0;
}
void reserve_frame(uint32_t frame_addr)
{
    set_frame(frame_addr);
}

void reserve_frames(uint32_t start_addr, uint32_t end_addr)
{
    // [start, end)
    for (uint32_t a = start_addr; a < end_addr; a += PAGE_SIZE) {
        set_frame(a);
    }
}
void frame_reserve_region(uint32_t start_addr, uint32_t end_addr)
{
    start_addr &= 0xFFFFF000u;
    end_addr   &= 0xFFFFF000u;

    for (uint32_t addr = start_addr; addr < end_addr; addr += PAGE_SIZE) {
        set_frame(addr);
    }
}
