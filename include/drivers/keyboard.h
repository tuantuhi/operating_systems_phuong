// include/drivers/keyboard.h
#ifndef KEYBOARD_H
#define KEYBOARD_H

// Cần tệp này vì chúng ta sử dụng registers_t
#include "idt/interrupts.h"

// Khởi tạo trình điều khiển bàn phím
void init_keyboard();

// Hàm xử lý ngắt bàn phím (sẽ được gọi bởi interrupts.c)
// Đây là khai báo công khai
void keyboard_handler(registers_t* regs);

#endif // KEYBOARD_H