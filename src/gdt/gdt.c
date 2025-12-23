#include "gdt/gdt.h"

// 6 descriptor:
// 0: null
// 1: kernel code (ring 0)
// 2: kernel data (ring 0)
// 3: user code   (ring 3)
// 4: user data   (ring 3)
// 5: TSS (sẽ được tss.c ghi sau bằng write_tss)
gdt_entry_t gdt_entries[6];
gdt_ptr_t   gdt_ptr;

// Bỏ static để các file khác (tss.c) gọi được
void gdt_set_gate(int32_t num, uint32_t base, uint32_t limit,
                  uint8_t access, uint8_t gran)
{
    gdt_entries[num].base_low    = (base & 0xFFFF);
    gdt_entries[num].base_middle = (base >> 16) & 0xFF;
    gdt_entries[num].base_high   = (base >> 24) & 0xFF;

    gdt_entries[num].limit_low   = (limit & 0xFFFF);
    gdt_entries[num].granularity = (limit >> 16) & 0x0F;

    gdt_entries[num].granularity |= (gran & 0xF0);
    gdt_entries[num].access       = access;
}

void init_gdt(void)
{
    // Con trỏ GDT
    gdt_ptr.limit = (sizeof(gdt_entry_t) * 6) - 1;
    gdt_ptr.base  = (uint32_t)&gdt_entries;

    // 0: Null descriptor
    gdt_set_gate(0, 0, 0, 0, 0);

    // 1: Kernel code segment: base 0, limit 4GiB, ring 0
    gdt_set_gate(1,
                 0x00000000,
                 0xFFFFFFFF,
                 0x9A,   // present, ring 0, code, readable
                 0xCF);  // 4KiB granularity, 32-bit

    // 2: Kernel data segment: base 0, limit 4GiB, ring 0
    gdt_set_gate(2,
                 0x00000000,
                 0xFFFFFFFF,
                 0x92,   // present, ring 0, data, writable
                 0xCF);

    // 3: User code segment: base 0, limit 4GiB, ring 3
    gdt_set_gate(3,
                 0x00000000,
                 0xFFFFFFFF,
                 0xFA,   // present, ring 3, code, readable
                 0xCF);

    // 4: User data segment: base 0, limit 4GiB, ring 3
    gdt_set_gate(4,
                 0x00000000,
                 0xFFFFFFFF,
                 0xF2,   // present, ring 3, data, writable
                 0xCF);

    // 5: TSS descriptor – sẽ được điền sau bởi write_tss(5, ...)
    gdt_set_gate(5, 0, 0, 0, 0);

    // Nạp GDT mới
    asm volatile("lgdt %0" : : "m"(gdt_ptr));

    // Nạp lại các segment register và nhảy xa để flush CS
    asm volatile(
        "mov $0x10, %%ax\n"   // selector data kernel: index 2, RPL 0
        "mov %%ax, %%ds\n"
        "mov %%ax, %%es\n"
        "mov %%ax, %%fs\n"
        "mov %%ax, %%gs\n"
        "mov %%ax, %%ss\n"
        "ljmp $0x08, $.flush\n" // selector code kernel: index 1, RPL 0
        ".flush:\n"
        :
        :
        : "eax"
    );
}
