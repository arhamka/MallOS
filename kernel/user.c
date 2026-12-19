#include "task.h"

static void protect(void) {
    u32 features, leaf = 7, sub = 0;
    __asm__ volatile("cpuid" : "=b"(features), "+a"(leaf), "+c"(sub) :: "rdx");
    u64 cr4;
    __asm__ volatile("mov %%cr4,%0" : "=r"(cr4));
    if (features & (1<<7)) cr4 |= 1<<20; // SMEP
    if (features & (1<<20)) cr4 |= 1<<21; // SMAP
    __asm__ volatile("mov %0,%%cr4" :: "r"(cr4) : "memory");
    // Only the configured interrupt gate may enter the kernel from user mode.
    u32 low,high;
    __asm__ volatile("rdmsr" : "=a"(low),"=d"(high) : "c"(0xc0000080));
    __asm__ volatile("wrmsr" :: "a"(low & ~1U),"d"(high),"c"(0xc0000080));
    __asm__ volatile("wrmsr" :: "a"(0),"d"(0),"c"(0x174));
}

void ring_test(void) {
    protect();
    u64 before = free_pages, used = heap_used;
    for (unsigned i = 0; i < 2; ++i) {
        // UD2 and CLI must trap on the thread's own TSS.RSP0 stack.
        static const u8 code[] = {0x0f,0x0b,0xfa};
        struct process *p = process_new(NULL,0);
        u64 ip = 0x400000;
        KASSERT(p && page_new(p->space,ip,USER|EXEC));
        memcpy((void *)(hhdm+translate(p->space,ip,USER)),code,sizeof(code));
        KASSERT(!user_thread(p,KBASE,0) && user_thread(p,ip+2*i,0));
        while (state_of(p) != ZOMBIE) sleep_ticks(1);
        int status;
        KASSERT(collect(0,p->pid,&status) && status == (i ? 141 : 134));
        KASSERT(before == free_pages && used == heap_used);
    }
    log_start("PASS", "Ring three invalid opcode and privileged instruction\n");
}
