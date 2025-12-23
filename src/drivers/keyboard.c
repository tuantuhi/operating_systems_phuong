// src/drivers/keyboard.c
#include "drivers/keyboard.h"
#include "idt/interrupts.h"
#include "idt/ports.h"
#include "lib/std.h"
#include "lib/define.h" 

// Biến cục bộ để theo dõi vị trí con trỏ nhập liệu ở dòng cuối
static int input_cursor_x = 0;

const char scancode_to_ascii[] = {
    0,    27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,   '*',
    0,   ' ', 0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,   0,   0,   0,   0,   '-', '4', '5', '6', '+', '1',
    '2',  '3', '0', '.'
};

// Hàm hỗ trợ: In ký tự vào dòng cuối cùng (Dòng 24)
void print_input_char(char c) { 
    unsigned short* vga_buffer = (unsigned short*)VGA_ADDRESS;
    
    // Tính vị trí bắt đầu của dòng cuối cùng (dòng 24)
    // Lưu ý: VGA_HEIGHT và VGA_WIDTH được define trong lib/define.h hoặc lib/std.h
    // Nếu lỗi chưa define, hãy thay bằng số cứng: 24 * 80
    const int last_row_start = (25 - 1) * 80; 

    // Xử lý phím Enter
    if (c == '\n') {
        // Xóa dòng nhập liệu cũ để nhập dòng mới
        for (int i = 0; i < 80; i++) {
            vga_buffer[last_row_start + i] = ' ' | (0x07 << 8); // Trắng trên nền đen
        }
        input_cursor_x = 0;
        return;
    }

    // Xử lý phím Backspace
    if (c == '\b') {
        if (input_cursor_x > 0) {
            input_cursor_x--;
            vga_buffer[last_row_start + input_cursor_x] = ' ' | (0x07 << 8);
        }
        return;
    }

    // In ký tự ra màn hình nếu chưa hết dòng
    if (input_cursor_x < 80) {
        // Dùng màu xanh lá (0x02) để nổi bật
        vga_buffer[last_row_start + input_cursor_x] = c | (0x02 << 8);
        input_cursor_x++;
    }
}

// Hàm xử lý ngắt bàn phím
void keyboard_handler(registers_t* regs) {
    (void)regs; 
    uint8_t scancode = port_byte_in(0x60);

    // Chỉ xử lý khi phím được nhấn (mã quét < 0x80)
    if (scancode < sizeof(scancode_to_ascii)) {
        char c = scancode_to_ascii[scancode];
        if (c != 0) {
            // Gọi hàm in đặc biệt xuống đáy màn hình
            print_input_char(c);
        }
    }
}

void init_keyboard() {
    // Hàm này được kernel gọi để xác nhận driver đã sẵn sàng
    std_print("Keyboard Initialized (Custom Input Mode).\n");
}