#ifndef KHEAP_H
#define KHEAP_H

#include <stdint.h>

void  kheap_init(uint32_t start, uint32_t size);

/* malloc thường (align 4 bytes) */
void* kmalloc(uint32_t size);

/* malloc có align (dùng cho paging: align 4096) */
void* kmalloc_a(uint32_t size, uint32_t align);

void  kfree(void* ptr);

#endif
