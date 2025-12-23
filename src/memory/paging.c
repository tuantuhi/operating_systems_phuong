#include "memory/paging.h"
#include "memory/frame.h"
#include "memory/kheap.h"
#include "lib/std.h"

page_directory_t* kernel_directory;
page_directory_t* current_directory;

/* UPDATED signature */
extern void loadPageDirectory(uint32_t phys_addr);
extern void enablePaging(void);

static page_table_t* ensure_table(uint32_t table_idx, int user_access)
{
    if (!current_directory->tables[table_idx]) {
        page_table_t* table = (page_table_t*)kmalloc_a(sizeof(page_table_t), PAGE_SIZE);

        /* clear table */
        for (int i = 0; i < 1024; ++i) table->entries[i] = 0;

        current_directory->tables[table_idx] = table;

        uint32_t flags = 0x3;          /* P=1, RW=1 */
        if (user_access) flags |= 0x4; /* US=1 */
        current_directory->tables_phys[table_idx] = ((uint32_t)table) | flags;
    } else {
        if (user_access) current_directory->tables_phys[table_idx] |= 0x4;
    }

    return current_directory->tables[table_idx];
}

void init_paging(uint32_t mem_size)
{
    init_frame_allocator(mem_size);

    /* page directory MUST be 4KB aligned */
    kernel_directory  = (page_directory_t*)kmalloc_a(sizeof(page_directory_t), PAGE_SIZE);
    current_directory = kernel_directory;

    /* clear directory */
    for (int i = 0; i < 1024; ++i) {
        kernel_directory->tables[i] = 0;
        kernel_directory->tables_phys[i] = 0;
    }

    /* CR3 must point to PDE array (tables_phys) */
    kernel_directory->phys_addr = (uint32_t)&kernel_directory->tables_phys;

    std_print("[PAGING] dir=%x cr3=%x\n",
              (uint32_t)kernel_directory, kernel_directory->phys_addr);

    /* Identity-map 0..16MB (virt = phys), allow user for demo */
    const uint32_t IDMAP_END = 0x01000000u;

    /* reserve these frames so allocator won't reuse them later */
    frame_reserve_region(0x00000000u, IDMAP_END);

    for (uint32_t addr = 0; addr < IDMAP_END; addr += PAGE_SIZE) {
        uint32_t table_idx = addr / (PAGE_SIZE * 1024);
        uint32_t page_idx  = (addr / PAGE_SIZE) % 1024;

        page_table_t* table = ensure_table(table_idx, 1);

        /* PTE = phys | flags */
        table->entries[page_idx] = (addr & 0xFFFFF000u) | 0x7; /* P=1 RW=1 US=1 */
    }

    std_print("[PAGING] idmap done, loading CR3...\n");

    loadPageDirectory(kernel_directory->phys_addr);

    std_print("[PAGING] enabling PG...\n");
    enablePaging();

    std_print("[PAGING] enabled OK\n");
}

void switch_page_directory(page_directory_t* dir)
{
    current_directory = dir;
    loadPageDirectory(dir->phys_addr);
}

void map_page(uint32_t virt, int is_kernel, int is_writeable)
{
    /* giữ lại cho phần cấp phát “thật” về sau */
    uint32_t table_idx = virt / (PAGE_SIZE * 1024);
    uint32_t page_idx  = (virt / PAGE_SIZE) % 1024;

    page_table_t* table = ensure_table(table_idx, is_kernel ? 0 : 1);

    alloc_frame(&table->entries[page_idx], is_kernel, is_writeable);
    if (!is_kernel) table->entries[page_idx] |= 0x4; /* user */
}

page_directory_t* clone_directory(page_directory_t* src)
{
    return src; /* demo */
}
