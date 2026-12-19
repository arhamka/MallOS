#include "task.h"

struct thread threads[THREADS], *current;
static u64 next_id;
u64 switches;

void yield(void) {
    __asm__ volatile("int $129" ::: "memory");
}

static void trampoline(void (*entry)(void)) {
    entry();
    irq_save();
    current->state = ZOMBIE;
    yield();
    panic("Zombie resumed");
}

struct thread *thread_start(void (*entry)(void)) {
    if (!entry) return NULL;
    u64 flags = irq_save();
    struct thread *t = threads+1;
    while (t < threads+THREADS && t->state != UNUSED) ++t;
    if (t == threads+THREADS || next_id == UINT64_MAX || !(t->stack = kmalloc(STACK))) {
        irq_restore(flags);
        return NULL;
    }
    t->id = ++next_id;
    u64 top = (u64)t->stack+STACK;
    struct frame *f = t->frame = (void *)(top-sizeof(*f));
    memset(f,0,sizeof(*f));
    f->rip = (u64)trampoline;
    f->rdi = (u64)entry;
    f->rsp = top-8;
    f->cs = 8;
    f->ss = 16;
    f->flags = 0x202;
    t->fx[0] = 0x7f;
    t->fx[1] = 3;
    t->fx[25] = 0x1f;
    t->fx[24] = 0x80;
    t->state = READY;
    irq_restore(flags);
    return t;
}

// Called with interrupts masked, only after leaving the dead thread's stack.
static void reap(void) {
    for (struct thread *t = threads+1; t < threads+THREADS; ++t) {
        if (t == current || t->state != ZOMBIE) continue;
        KASSERT(kfree(t->stack));
        memset(t,0,sizeof(*t));
    }
}

struct frame *schedule(struct frame *f) {
    reap();
    current->frame = f;
    if (current->state == RUNNING) current->state = READY;
    unsigned i = current-threads;
    do i = (i+1)%THREADS; while (threads[i].state != READY);
    struct thread *next = &threads[i];
    if (current != next) {
        ++switches;
        __asm__ volatile("fxsave64 %0" : "=m"(current->fx));
        current = next;
        __asm__ volatile("fxrstor64 %0" :: "m"(current->fx));
        if (current->stack) kernel_stack((u64)current->stack+STACK);
    }
    current->state = RUNNING;
    return current->frame;
}

static unsigned finished;
static void worker(void) {
    volatile u64 id = current->id;
    for (unsigned i = 0; i < 10000; ++i) {
        u64 value = (id<<32) | i, out, gp;
        __asm__ volatile("mov %2,%%r11; movq %%r11,%%xmm1; int $129;"
                         "movq %%xmm1,%0; mov %%r11,%1"
                         : "=&r"(out), "=&r"(gp) : "r"(value) : "r11","memory","cc");
        KASSERT(gp == value && out == value && current->id == id);
    }
    ++finished;
}

void thread_test(void) {
    u64 cr0, cr4;
    __asm__ volatile("mov %%cr0,%0; mov %%cr4,%1" : "=r"(cr0),"=r"(cr4));
    // Use legacy FXSAVE state only. Disable FSGSBASE and OSXSAVE.
    cr0 = (cr0 | 34) & ~12ULL;
    cr4 = (cr4 | 0x600) & ~0x50000ULL;
    __asm__ volatile("mov %0,%%cr0; mov %1,%%cr4; fninit" :: "r"(cr0),"r"(cr4) : "memory");
    current = threads;
    current->id = ++next_id;
    current->state = RUNNING;
    size_t initial = heap_used;
    struct thread *a = thread_start(worker), *b = thread_start(worker);
    KASSERT(a && b && a->id != b->id && !thread_start(NULL));
    a->state = BLOCKED;
    yield();
    KASSERT(a->state == BLOCKED && !finished);
    a->state = READY;
    while (finished < 2) yield();
    reap();
    KASSERT(initial == heap_used && switches >= 20000);
    log_start("PASS", "Thread stacks registers and cleanup\n");
}
