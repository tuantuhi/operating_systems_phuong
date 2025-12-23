#include "idt/pic.h"
#include "idt/ports.h"

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define ICW1_INIT 0x10
#define ICW1_ICW4 0x01
#define ICW4_8086 0x01

void remap_pic(void)
{
    // Init sequence
    port_byte_out(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    port_byte_out(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);

    // Vector offsets
    port_byte_out(PIC1_DATA, 32);  // IRQ0..7  -> int 32..39
    port_byte_out(PIC2_DATA, 40);  // IRQ8..15 -> int 40..47

    // Cascade setup
    port_byte_out(PIC1_DATA, 4);   // slave on IRQ2
    port_byte_out(PIC2_DATA, 2);   // cascade identity

    // 8086 mode
    port_byte_out(PIC1_DATA, ICW4_8086);
    port_byte_out(PIC2_DATA, ICW4_8086);

    // IMPORTANT: mask everything except:
    // IRQ0 timer, IRQ1 keyboard, IRQ2 cascade (để không kẹt PIC)
    port_byte_out(PIC1_DATA, 0xF8); // 11111000 -> enable 0,1,2
    port_byte_out(PIC2_DATA, 0xFF); // mask all on slave for now
}
