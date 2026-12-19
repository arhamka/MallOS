#pragma once
#include "cpu.h"
#define PORT(type, suffix)                                                                         \
    static inline type in##suffix(u16 port) {                                                      \
        type x;                                                                                    \
        __asm__ volatile("in %1,%0" : "=a"(x) : "Nd"(port) : "memory");                            \
        return x;                                                                                  \
    }                                                                                              \
    static inline void out##suffix(u16 port, type x) {                                             \
        __asm__ volatile("out %0,%1" ::"a"(x), "Nd"(port) : "memory");                             \
    }
PORT(u8, b)
PORT(u16, w)
PORT(u32, l)
