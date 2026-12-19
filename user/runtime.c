#include "runtime.h"
#include <stdarg.h>

_Noreturn void _start(long arg) {
    application(arg);
    stop(0);
}
void *memcpy(void *dst, const void *src, size_t n) {
    for (size_t i = 0; i < n; i++)
        ((char *)dst)[i] = ((const char *)src)[i];
    return dst;
}
void *memset(void *dst, int value, size_t n) {
    for (size_t i = 0; i < n; i++)
        ((unsigned char *)dst)[i] = value;
    return dst;
}
size_t strlen(const char *s) {
    size_t n = 0;
    while (s[n])
        n++;
    return n;
}
int strcmp(const char *s, const char *t) {
    while (*s && *s == *t) {
        s++;
        t++;
    }
    return (unsigned char)*s - (unsigned char)*t;
}
long print(const char *fmt, ...) {
    char buf[256];
    unsigned n = 0;
    va_list args;
    va_start(args, fmt);
    while (*fmt && n < sizeof(buf)) {
        if (*fmt != '%') {
            buf[n++] = *fmt++;
            continue;
        }
        fmt++;
        if (*fmt == 's') {
            const char *s = va_arg(args, const char *);
            while (*s && n < sizeof(buf))
                buf[n++] = *s++;
            if (*s)
                goto bad;
        } else if (*fmt == 'u') {
            unsigned x = va_arg(args, unsigned);
            char digits[10];
            unsigned i = 0;
            do {
                digits[i++] = '0' + x % 10;
                x /= 10;
            } while (x);
            if (i > sizeof(buf) - n)
                goto bad;
            while (i)
                buf[n++] = digits[--i];
        } else if (*fmt == '%')
            buf[n++] = '%';
        else
            goto bad;
        fmt++;
    }
    if (*fmt)
        goto bad;
    va_end(args);
    return call(OUTPUT, (long)buf, n);
bad:
    va_end(args);
    return INVALID;
}
long load_file(const char *path, void *buf, size_t cap) {
    int fd = open_file(path, 0);
    if (fd < 0)
        return fd;
    struct info m;
    long result = stat_file(fd, &m);
    if (!result && m.size > cap)
        result = FULL;
    while (result >= 0 && result < m.size) {
        unsigned left = m.size - result;
        long r = read_file(fd, (char *)buf + result, left > 4096 ? 4096 : left);
        if (r <= 0) {
            result = r ? r : IO_ERROR;
            break;
        }
        result += r;
    }
    close_file(fd);
    return result;
}
long config(const char *path, char *buf, size_t cap) {
    if (!cap)
        return INVALID;
    long n = load_file(path, buf, cap - 1);
    if (n < 0)
        return n;
    if (n && buf[n - 1] == '\n')
        n--;
    buf[n] = 0;
    return n;
}
