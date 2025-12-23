#ifndef PORTS_H
#define PORTS_H

#include <stdint.h>

uint8_t port_byte_in(uint16_t port);
void    port_byte_out(uint16_t port, uint8_t data);

/* chèn delay I/O nhỏ, hữu ích khi remap PIC */
void    io_wait(void);

#endif
