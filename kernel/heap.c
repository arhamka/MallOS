#include "memory.h"

#define CAPACITY (2*1024*1024)
struct block {
    size_t bytes;
    struct block *next;
    bool busy;
    u64 pad;
};
static struct block *const first = (void *)KBASE;
size_t heap_used;

void *kmalloc(size_t n) {
    if (!n || n > CAPACITY) return NULL;
    n = (n+15) & ~(size_t)15;
    u64 flags = irq_save();
    void *ptr = NULL;
    for (struct block *b = first; b; b = b->next) {
        if (b->busy || b->bytes < n) continue;
        if (b->bytes >= n + sizeof(*b) + 16) {
            struct block *rest = (void *)((u64)(b+1)+n);
            *rest = (struct block){b->bytes-n-sizeof(*b), b->next, false, 0};
            b->bytes = n;
            b->next = rest;
        }
        b->busy = true;
        heap_used += b->bytes;
        ptr = b+1;
        break;
    }
    irq_restore(flags);
    return ptr;
}

static void join(struct block *b) {
    if (b->next && !b->next->busy) {
        b->bytes += sizeof(*b) + b->next->bytes;
        b->next = b->next->next;
    }
}

bool kfree(void *ptr) {
    u64 flags = irq_save();
    bool found = false;
    struct block *prev = NULL;
    for (struct block *b = first; b; prev = b, b = b->next) {
        if (b+1 != ptr || !b->busy) continue;
        heap_used -= b->bytes;
        b->busy = false;
        join(b);
        if (prev && !prev->busy) join(prev);
        found = true;
        break;
    }
    irq_restore(flags);
    return found;
}

void heap_init(void) {
    for (u64 i = 0; i < CAPACITY; i += PAGE) KASSERT(page_new(root(), KBASE+i, WRITE));
    first->bytes = CAPACITY-sizeof(*first);
    KASSERT(!kmalloc(0) && !kmalloc(SIZE_MAX) && !kfree(NULL));
    u8 *slots[128];
    for (int round = 0; round < 64; ++round) {
        for (unsigned i = 0; i < 128; ++i) {
            size_t n = (i*139+round)%8192+1;
            slots[i] = kmalloc(n);
            KASSERT(slots[i] && !((u64)slots[i] % 16));
            memset(slots[i], i, n);
        }
        for (unsigned j = 0; j < 128; ++j) {
            unsigned i = (j*71)%128;
            KASSERT(slots[i][(i*139+round)%8192] == i);
            KASSERT(!kfree(slots[i]+1) && kfree(slots[i]) && !kfree(slots[i]));
        }
    }
    void *all = kmalloc(CAPACITY-sizeof(*first));
    KASSERT(all && !kmalloc(1) && kfree(all) && !heap_used);
    log_start("PASS", "Heap stress and coalescing\n");
}
