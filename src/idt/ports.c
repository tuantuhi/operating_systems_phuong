#include "idt/ports.h"

/* Read a byte from an I/O port */
uint8_t port_byte_in(uint16_t port)
{
    uint8_t ret;
    __asm__ volatile ("inb %1, %0"
                      : "=a"(ret)
                      : "Nd"(port));
    return ret;
}

/* Write a byte to an I/O port */
void port_byte_out(uint16_t port, uint8_t data)
{
    __asm__ volatile ("outb %0, %1"
                      :
                      : "a"(data), "Nd"(port));
}

/* Small I/O delay */
void io_wait(void)
{
    __asm__ volatile ("outb %0, $0x80"
                      :
                      : "a"((uint8_t)0));
}
