#ifndef USERMODE_H
#define USERMODE_H

#include <stdint.h>
#include "memory/paging.h"

void create_user_process(void (*entry)());
void enter_user_mode(uint32_t entry, uint32_t user_stack);

#endif
