// src/lib/std.c
#include "lib/define.h"
#include <stdarg.h>

int CURSOR_X = 0;
int CURSOR_Y = 0;

// --- QUAN TRỌNG: Chia màn hình ---
// Chúng ta chỉ dùng 24 dòng đầu cho log hệ thống.
// Dòng thứ 25 (index 24) được dành riêng cho thanh nhập liệu của bàn phím.
#define LOG_HEIGHT 24 

void itoa(int n, char str[])
{
    int i           = 0;
    int is_negative = 0;

    if (n == 0)
    {
        str[i++] = '0';
        str[i]   = '\0';
        return;
    }

    if (n < 0)
    {
        is_negative = 1;
        n           = -n;
    }

    while (n != 0)
    {
        int rem  = n % 10;
        str[i++] = rem + '0';
        n        = n / 10;
    }

    if (is_negative)
    {
        str[i++] = '-';
    }

    str[i] = '\0'; 

    for (int j = 0, k = i - 1; j < k; j++, k--)
    {
        char temp = str[j];
        str[j]    = str[k];
        str[k]    = temp;
    }
}

/*
 * Scrolls the screen up by one line WITHIN THE LOG AREA.
 */
void scroll()
{
    unsigned short* vga_buffer = (unsigned short*)VGA_ADDRESS;
    
    // Chỉ di chuyển nội dung trong vùng LOG_HEIGHT (0 đến 23)
    // Dòng 24 (Input) sẽ không bị đụng đến.
    for (int y = 0; y < LOG_HEIGHT - 1; y++)
    {
        for (int x = 0; x < VGA_WIDTH; x++)
        {
            const int current_index   = y * VGA_WIDTH + x;
            const int next_index      = (y + 1) * VGA_WIDTH + x;
            vga_buffer[current_index] = vga_buffer[next_index];
        }
    }
    
    // Xóa dòng cuối cùng của vùng LOG (tức là dòng 23)
    for (int x = 0; x < VGA_WIDTH; x++)
    {
        const int index   = (LOG_HEIGHT - 1) * VGA_WIDTH + x;
        vga_buffer[index] = ' ' | (0x07 << 8);
    }
    
    // Đặt lại con trỏ ở dòng cuối cùng của vùng LOG
    CURSOR_Y = LOG_HEIGHT - 1;
}

void putchar(char c)
{
    unsigned short* vga_buffer = (unsigned short*)VGA_ADDRESS;

    if (c == '\n')
    {
        CURSOR_X = 0;
        CURSOR_Y++;
    }
    else
    {
        const int index = CURSOR_Y * VGA_WIDTH + CURSOR_X;
        vga_buffer[index] = c | (0x07 << 8);
        CURSOR_X++;
    }

    if (CURSOR_X >= VGA_WIDTH)
    {
        CURSOR_X = 0;
        CURSOR_Y++;
    }

    // Nếu con trỏ chạm đến giới hạn vùng LOG, thực hiện cuộn
    if (CURSOR_Y >= LOG_HEIGHT)
    {
        scroll();
    }
}

void std_clear_screen()
{
    unsigned short* vga_buffer = (unsigned short*)VGA_ADDRESS;
    // Chỉ xóa vùng LOG, giữ lại vùng Input nếu có
    for (int y = 0; y < LOG_HEIGHT; y++)
    {
        for (int x = 0; x < VGA_WIDTH; x++)
        {
            const int index = y * VGA_WIDTH + x;
            vga_buffer[index] = ' ' | (0x07 << 8);
        }
    }
    CURSOR_X = 0;
    CURSOR_Y = 0;
}

void std_print(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    for (int i = 0; format[i] != '\0'; i++)
    {
        if (format[i] != '%')
        {
            putchar(format[i]);
            continue;
        }

        i++;

        switch (format[i])
        {
        case 'd': 
        {
            int  num = va_arg(args, int); 
            char str_num[32];
            itoa(num, str_num); 
            for (int j = 0; str_num[j] != '\0'; j++)
            {
                putchar(str_num[j]);
            }
            break;
        }
        case 's': 
        {
            const char* str = va_arg(args, const char*); 
            for (int j = 0; str[j] != '\0'; j++)
            {
                putchar(str[j]);
            }
            break;
        }
        case 'c': 
        {
            char c = (char)va_arg(args, int); 
            putchar(c);
            break;
        }
        case '%': 
        {
            putchar('%');
            break;
        }
        default: 
        {
            putchar('%');
            putchar(format[i]);
            break;
        }
        }
    }

    va_end(args); 
}