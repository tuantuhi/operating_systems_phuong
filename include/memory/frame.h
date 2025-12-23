#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>

extern uint32_t kernel_limit;
extern uint32_t nframes;

void init_frame_allocator(uint32_t total_mem);
void alloc_frame(uint32_t* page_entry, int is_kernel, int is_writeable);
void free_frame(uint32_t* page_entry);

/* NEW: reserve frames (mark used) */
void frame_reserve_region(uint32_t start_addr, uint32_t end_addr);

#endif
