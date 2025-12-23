#include "memory/kheap.h"
#include "lib/std.h"

static uint32_t heap_start = 0;
static uint32_t heap_end   = 0;
static uint32_t placement_addr = 0;

/* Bootstrap allocator: dùng trước khi heap_init.
   Chọn 2MB cho an toàn (thường kernel load ~1MB). Nếu kernel bạn to, tăng lên 4MB. */
#ifndef BOOT_PLACEMENT_START
#define BOOT_PLACEMENT_START 0x00200000
#endif
static uint32_t boot_placement = BOOT_PLACEMENT_START;

static inline uint32_t align_up(uint32_t x, uint32_t a)
{
    if (a == 0) return x;
    uint32_t mask = a - 1;
    return (x + mask) & ~mask;
}

void kheap_init(uint32_t start, uint32_t size)
{
    heap_start = start;
    heap_end   = start + size;
    placement_addr = start;
}

void* kmalloc_a(uint32_t size, uint32_t align)
{
    if (size == 0) return (void*)0;

    /* Heap chưa init -> dùng bootstrap placement */
    if (heap_end == 0) {
        boot_placement = align_up(boot_placement, (align ? align : 4));
        uint32_t addr = boot_placement;
        boot_placement += size;
        return (void*)addr;
    }

    placement_addr = align_up(placement_addr, (align ? align : 4));
    uint32_t addr = placement_addr;
    placement_addr += size;

    if (placement_addr >= heap_end) {
        std_print("Kheap overflow! addr=%x end=%x\n", placement_addr, heap_end);
        for(;;) { __asm__ volatile("cli; hlt"); }
    }
    return (void*)addr;
}

void* kmalloc(uint32_t size)
{
    return kmalloc_a(size, 4);
}

void kfree(void* ptr)
{
    (void)ptr; // bump allocator demo
}
