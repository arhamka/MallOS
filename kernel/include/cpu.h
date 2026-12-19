#pragma once
#include "console.h"
#include <stdbool.h>
#include <stddef.h>

typedef uint64_t u64;
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;

// entry.asm normalizes exceptions to this layout before calling C.
struct frame {
    u64 ds, es, fs, gs;
    u64 r15,r14,r13,r12,r11,r10,r9,r8,rdi,rsi,rbp,rdx,rcx,rbx,rax;
    u64 vector,error,rip,cs,flags,rsp,ss;
};
_Static_assert(sizeof(struct frame) == 208, "interrupt ABI");

static inline u64 irq_save(void) {
    u64 f;
    __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory");
    return f;
}
static inline void irq_restore(u64 f) {
    if (f & 512) __asm__ volatile("sti" ::: "memory");
}
static inline u64 root(void) {
    u64 p;
    __asm__ volatile("mov %%cr3,%0" : "=r"(p));
    return p;
}
static inline void activate(u64 p) {
    __asm__ volatile("mov %0,%%cr3" :: "r"(p) : "memory");
}
extern volatile u64 ticks;
extern u64 vectors[256];
extern u64 hhdm;
#define HZ 500
void cpu_init(u64 rsdp, u64 offset, u64 image_delta);
void kernel_stack(u64 top);
void route_timer(u64 rsdp, u64 delta);
void eoi(void);
