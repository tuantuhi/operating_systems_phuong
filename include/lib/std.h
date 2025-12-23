#ifndef STD_H_
#define STD_H_

#include <stdint.h>

/* integer to ASCII */
void itoa(int n, char str[]);

/* log area print (scroll) */
void scroll(void);
void putchar(char c);
void std_clear_screen(void);
void std_print(const char* format, ...);
void std_print_uint(uint32_t num);

/* ================== NEW: fixed-position VGA helpers ================== */
void std_put_at(int x, int y, char c, uint8_t color);
void std_puts_at(int x, int y, const char* s, uint8_t color);
void std_clear_row(int y, uint8_t color);

/* fixed-width numbers so it overwrites previous value cleanly */
void std_put_uint_at(int x, int y, uint32_t v, uint8_t color, int width);
void std_put_hex_at (int x, int y, uint32_t v, uint8_t color);

#endif
