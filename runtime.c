#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "platform.h"

void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst; const unsigned char *s = src;
    while (n--) *d++ = *s++;
    return dst;
}
void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst; const unsigned char *s = src;
    if (d < s) while (n--) *d++ = *s++;
    else { d += n; s += n; while (n--) *--d = *--s; }
    return dst;
}
void *memset(void *dst, int value, size_t n)
{
    unsigned char *d = dst;
    while (n--) *d++ = (unsigned char)value;
    return dst;
}
int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    while (n--) { if (*x != *y) return (int)*x - (int)*y; ++x; ++y; }
    return 0;
}
size_t strlen(const char *s)
{
    const char *p = s;
    while (*p) ++p;
    return (size_t)(p - s);
}
static void decimal(uint32_t number)
{
    char buf[11]; unsigned int i = 10;
    buf[i] = 0;
    do { buf[--i] = (char)('0' + number % 10U); number /= 10U; } while (number);
    serial_puts(buf + i);
}
/* Proper va_list instead of depending on the compiler's stack frame layout. */
void ConsolePrintf(char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    while (*fmt) {
        char one[2] = {0, 0};
        if (*fmt != '%') { one[0] = *fmt++; serial_puts(one); continue; }
        ++fmt;
        switch (*fmt) {
        case 's': serial_puts(va_arg(ap, const char *)); break;
        case 'u': decimal(va_arg(ap, unsigned int)); break;
        case 'd': {
            int value = va_arg(ap, int);
            if (value < 0) { serial_puts("-"); decimal(0U - (uint32_t)value); }
            else decimal((uint32_t)value);
            break;
        }
        case 'x': case 'X': serial_hex(va_arg(ap, unsigned int)); break;
        case 'c': one[0] = (char)va_arg(ap, int); serial_puts(one); break;
        case '%': serial_puts("%"); break;
        case 0: va_end(ap); return;
        default: serial_puts("?"); break;
        }
        ++fmt;
    }
    va_end(ap);
}
