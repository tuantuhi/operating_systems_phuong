#include "lib/define.h"
#include <stdarg.h>
#include <stdint.h>

int CURSOR_X = 0;
int CURSOR_Y = 0;

/* Layout:
   row 0..2 : status dashboard (fixed)
   row 3..23: log scroll
   row 24   : keyboard input (your driver)
*/
#define STATUS_ROWS   3
#define INPUT_ROW     (VGA_HEIGHT - 1)
#define LOG_FIRST_ROW (STATUS_ROWS)
#define LOG_LAST_ROW  (INPUT_ROW - 1)

static inline void vga_write_cell(int x, int y, char c, uint8_t color)
{
    volatile uint16_t* vga = (volatile uint16_t*)VGA_ADDRESS;
    const int idx = y * VGA_WIDTH + x;
    vga[idx] = (uint16_t)c | ((uint16_t)color << 8);
}

void std_put_at(int x, int y, char c, uint8_t color)
{
    if (x < 0 || x >= VGA_WIDTH) return;
    if (y < 0 || y >= VGA_HEIGHT) return;
    vga_write_cell(x, y, c, color);
}

void std_puts_at(int x, int y, const char* s, uint8_t color)
{
    if (!s) return;
    int cx = x;
    while (*s && cx < VGA_WIDTH) {
        std_put_at(cx++, y, *s++, color);
    }
}

void std_clear_row(int y, uint8_t color)
{
    if (y < 0 || y >= VGA_HEIGHT) return;
    for (int x = 0; x < VGA_WIDTH; ++x) {
        vga_write_cell(x, y, ' ', color);
    }
}

/* ===== number helpers ===== */
static void utoa(uint32_t n, char out[])
{
    int i = 0;
    if (n == 0) { out[i++]='0'; out[i]=0; return; }
    while (n) { out[i++] = (char)('0' + (n % 10)); n /= 10; }
    out[i]=0;
    for (int j=0,k=i-1;j<k;j++,k--){ char t=out[j]; out[j]=out[k]; out[k]=t; }
}

static void utohex(uint32_t v, char out[])
{
    const char* h="0123456789ABCDEF";
    int i=0;
    out[i++]='0'; out[i++]='x';
    for (int sh=28; sh>=0; sh-=4) out[i++] = h[(v>>sh)&0xF];
    out[i]=0;
}

void std_put_uint_at(int x, int y, uint32_t v, uint8_t color, int width)
{
    char buf[16];
    utoa(v, buf);

    /* clear/pad fixed width */
    for (int i = 0; i < width; ++i) std_put_at(x + i, y, ' ', color);

    /* right-align inside width */
    int len = 0; while (buf[len]) len++;
    int start = x + (width - len);
    if (start < x) start = x;

    for (int i = 0; buf[i] && (start + i) < (x + width); ++i) {
        std_put_at(start + i, y, buf[i], color);
    }
}

void std_put_hex_at(int x, int y, uint32_t v, uint8_t color)
{
    char buf[16];
    utohex(v, buf);
    std_puts_at(x, y, buf, color);
}

/* ===== existing functions ===== */
void itoa(int n, char str[])
{
    int i = 0, neg = 0;
    if (n == 0) { str[i++]='0'; str[i]=0; return; }
    if (n < 0) { neg = 1; n = -n; }
    while (n) { int r = n % 10; str[i++] = (char)('0' + r); n/=10; }
    if (neg) str[i++]='-';
    str[i]=0;
    for (int j=0,k=i-1;j<k;j++,k--){ char t=str[j]; str[j]=str[k]; str[k]=t; }
}

/* Scroll ONLY log area rows [LOG_FIRST_ROW..LOG_LAST_ROW] */
void scroll(void)
{
    volatile uint16_t* vga = (volatile uint16_t*)VGA_ADDRESS;

    for (int y = LOG_FIRST_ROW; y < LOG_LAST_ROW; ++y) {
        for (int x = 0; x < VGA_WIDTH; ++x) {
            vga[y * VGA_WIDTH + x] = vga[(y + 1) * VGA_WIDTH + x];
        }
    }

    /* clear last log row */
    for (int x = 0; x < VGA_WIDTH; ++x) {
        vga[LOG_LAST_ROW * VGA_WIDTH + x] = (uint16_t)' ' | ((uint16_t)0x07 << 8);
    }

    CURSOR_Y = LOG_LAST_ROW;
    CURSOR_X = 0;
}

void putchar(char c)
{
    /* keep log cursor inside log area */
    if (CURSOR_Y < LOG_FIRST_ROW) {
        CURSOR_Y = LOG_FIRST_ROW;
        CURSOR_X = 0;
    }

    if (c == '\n') {
        CURSOR_X = 0;
        CURSOR_Y++;
    } else {
        vga_write_cell(CURSOR_X, CURSOR_Y, c, 0x07);
        CURSOR_X++;
    }

    if (CURSOR_X >= VGA_WIDTH) {
        CURSOR_X = 0;
        CURSOR_Y++;
    }

    if (CURSOR_Y > LOG_LAST_ROW) {
        scroll();
    }
}

void std_clear_screen(void)
{
    /* clear status rows */
    for (int y = 0; y < STATUS_ROWS; ++y) std_clear_row(y, 0x07);

    /* clear log rows */
    for (int y = LOG_FIRST_ROW; y <= LOG_LAST_ROW; ++y) std_clear_row(y, 0x07);

    /* clear input row too (optional – bạn muốn giữ thì bỏ dòng này) */
    std_clear_row(INPUT_ROW, 0x07);

    CURSOR_X = 0;
    CURSOR_Y = LOG_FIRST_ROW;
}

void std_print(const char* format, ...)
{
    va_list args;
    va_start(args, format);

    for (int i = 0; format[i] != '\0'; i++)
    {
        if (format[i] != '%') {
            putchar(format[i]);
            continue;
        }

        i++;
        char f = format[i];

        if (f == 'd') {
            int num = va_arg(args, int);
            char buf[32];
            itoa(num, buf);
            for (int j=0; buf[j]; ++j) putchar(buf[j]);
        }
        else if (f == 'u') {
            uint32_t num = va_arg(args, uint32_t);
            char buf[32];
            utoa(num, buf);
            for (int j=0; buf[j]; ++j) putchar(buf[j]);
        }
        else if (f == 'x') {
            uint32_t num = va_arg(args, uint32_t);
            char buf[32];
            utohex(num, buf);
            for (int j=0; buf[j]; ++j) putchar(buf[j]);
        }
        else if (f == 's') {
            const char* s = va_arg(args, const char*);
            if (!s) s = "(null)";
            for (int j=0; s[j]; ++j) putchar(s[j]);
        }
        else if (f == 'c') {
            char c = (char)va_arg(args, int);
            putchar(c);
        }
        else if (f == '%') {
            putchar('%');
        }
        else {
            putchar('%');
            putchar(f);
        }
    }

    va_end(args);
}

void std_print_uint(uint32_t num)
{
    char buf[32];
    utoa(num, buf);
    std_print("%s", buf);
}
