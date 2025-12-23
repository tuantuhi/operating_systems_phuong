#include "process/usermode.h"
#include "memory/paging.h"
#include "memory/frame.h"
#include "lib/std.h"

extern void switch_page_directory(page_directory_t* dir);
extern void enter_user_mode(uint32_t entry, uint32_t stack);

void create_user_process(void (*entry)()) {
    page_directory_t* user_dir = clone_directory(current_directory);

    uint32_t user_code  = 0x00400000;
    uint32_t user_stack = 0xBFFFE000;

    // map trang user, frame được lấy ở vùng 2 phần 3 phía user
    map_page(user_code, 0, 1);
    map_page(user_stack, 0, 1);

    switch_page_directory(user_dir);
    enter_user_mode((uint32_t)entry, user_stack);
}
