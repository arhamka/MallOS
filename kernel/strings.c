#include <string.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>

int memcmp(const void *x, const void *y, size_t n) {
    const unsigned char *a = x, *b = y;
    for (size_t i = 0; i < n; ++i)
        if (a[i] != b[i])
            return a[i] - b[i];
    return 0;
}
void *memmove(void *dst, const void *src, size_t n) {
    if ((uintptr_t)dst <= (uintptr_t)src)
        return memcpy(dst, src, n);
    while (n) {
        n--;
        ((char *)dst)[n] = ((const char *)src)[n];
    }
    return dst;
}
size_t strlen(const char *s) {
    size_t i = 0;
    while (s[i])
        i++;
    return i;
}
int strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (!a[i] || a[i] != b[i])
            return (unsigned char)a[i] - (unsigned char)b[i];
    return 0;
}
// lwIP interface suffixes are unsigned decimal.
int atoi(const char *s) {
    int n = 0;
    while (*s >= '0' && *s <= '9') {
        int d = *s++ - '0';
        if (n > (INT_MAX - d)/10)
            return INT_MAX;
        n = n*10 + d;
    }
    return n;
}
