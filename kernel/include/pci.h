#pragma once
#include "ports.h"
#include "memory.h"

// Root bus configuration mechanism 1. Caller serializes address/data pairs.
static inline u32 pci(unsigned fn, unsigned reg) {
    outl(0xcf8, 0x80000000 | (fn << 8) | reg);
    return inl(0xcfc);
}
static inline u64 dma(const void *p) {
    return translate(kernel_root, (u64)p, WRITE);
}
struct desc {
    u64 addr;
    u32 len;
    u16 flags, next;
};
