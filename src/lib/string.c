#include <stdint.h>

void* memset(void* dst, int value, uint32_t count) {
    unsigned char* p = (unsigned char*)dst;
    unsigned char v  = (unsigned char)value;

    for (uint32_t i = 0; i < count; ++i) {
        p[i] = v;
    }
    return dst;
}
