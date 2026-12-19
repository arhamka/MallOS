#pragma once
#include "abi.h"

static inline long call(long n, long a, long b) {
    __asm__ volatile("int $128" : "+a"(n) : "D"(a), "S"(b) : "memory", "cc");
    return n;
}
static inline _Noreturn void stop(int status) {
    call(EXIT, status, 0);
    __builtin_trap();
}
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x))                                                                                  \
            stop(__LINE__ % 126 + 1);                                                              \
    } while (0)
#define PRINT(s) CHECK(call(OUTPUT, (long)(s), sizeof(s) - 1) == sizeof(s) - 1)

static inline long call3(long n, long a, long b, long c) {
    __asm__ volatile("int $128" : "+a"(n) : "D"(a), "S"(b), "d"(c) : "memory", "cc");
    return n;
}
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
void *memcpy(void *, const void *, size_t);
void *memset(void *, int, size_t);
size_t strlen(const char *);
int strcmp(const char *, const char *);
// Caller reserves at least 11 bytes.
static inline char *decimal(char *p, unsigned value) {
    char digits[10];
    unsigned n = 0;
    do {
        digits[n++] = '0' + value%10;
        value /= 10;
    } while (value);
    while (n)
        *p++ = digits[--n];
    *p = 0;
    return p;
}
long print(const char *fmt, ...);
static inline long open_file(const char *p, unsigned flags) {
    return call(OPEN, (long)p, flags);
}
static inline long close_file(int fd) {
    return call(CLOSE, fd, 0);
}
static inline long read_file(int fd, void *p, size_t n) {
    return call3(READ, fd, (long)p, n);
}
static inline long write_file(int fd, const void *p, size_t n) {
    return call3(SAVE, fd, (long)p, n);
}
static inline long stat_file(int fd, struct info *m) {
    return call(STAT, fd, (long)m);
}
static inline long list(int fd, struct info *m) {
    return call(LIST, fd, (long)m);
}
static inline long erase(const char *path) {
    return call(UNLINK, (long)path, 0);
}
static inline long next_event(struct event *e) {
    return call(INPUT, (long)e, 0);
}
static inline long now(void) {
    return call(CLOCK, 0, 0);
}
static inline long delay(long ticks) {
    return call(SLEEP, ticks, 0);
}
long load_file(const char *, void *, size_t);
long config(const char *, char *, size_t);
void application(long arg);
