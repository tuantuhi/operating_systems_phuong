#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>

#define PAGE_SIZE 4096

typedef struct page_table {
    uint32_t entries[1024];
} page_table_t;

typedef struct page_directory {
    page_table_t* tables[1024];
    uint32_t tables_phys[1024];
    uint32_t phys_addr;
} page_directory_t;

void init_paging(uint32_t mem_size);
void switch_page_directory(page_directory_t* dir);

// map một địa chỉ ảo, frame sẽ tự chọn
void map_page(uint32_t virt, int is_kernel, int is_writeable);

page_directory_t* clone_directory(page_directory_t* src);
extern page_directory_t* kernel_directory;
extern page_directory_t* current_directory;

#endif
