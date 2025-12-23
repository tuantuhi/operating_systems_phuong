#include "gdt/tss.h"
#include "gdt/gdt.h"
#include "lib/std.h"
#include "lib/string.h"

extern void tss_flush();

tss_entry_t tss_entry;

void write_tss(int32_t num, uint16_t ss0, uint32_t esp0) {
    uint32_t base  = (uint32_t)&tss_entry;
    uint32_t limit = sizeof(tss_entry_t) - 1;

    gdt_set_gate(num, base, limit, 0x89, 0x00);
    memset(&tss_entry, 0, sizeof(tss_entry));

    tss_entry.ss0 = ss0;
    tss_entry.esp0 = esp0;
    tss_entry.iomap_base = sizeof(tss_entry_t);

    /* đúng theo GDT bạn set:
       user code = 0x1B, user data = 0x23 */
    tss_entry.cs = 0x1B;
    tss_entry.ss = tss_entry.ds = tss_entry.es =
    tss_entry.fs = tss_entry.gs = 0x23;
}

void set_kernel_stack(uint32_t stack) { tss_entry.esp0 = stack; }

void install_tss() {
    write_tss(5, 0x10, 0);
    tss_flush();
}
