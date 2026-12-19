#include "sync.h"

u64 blocks, acquires, violations;
u64 spin_lock(struct spinlock *s) {
    u64 flags = irq_save();
    while (__atomic_exchange_n(&s->word, 1, __ATOMIC_ACQUIRE))
        __asm__ volatile("pause");
    return flags;
}
void spin_unlock(struct spinlock *s, u64 flags) {
    __atomic_store_n(&s->word, 0, __ATOMIC_RELEASE);
    irq_restore(flags);
}
// Condition test and enqueue must be atomic on this CPU.
void park(const void *key) {
    KASSERT(!(irq_save() & 512) && key);
    blocks++;
    current->waiting = key;
    current->state = BLOCKED;
    yield();
}
void broadcast(const void *key) {
    u64 flags = irq_save();
    for (struct thread *t = threads; t < threads + THREADS; t++)
        if (t->state == BLOCKED && t->waiting == key) {
            t->waiting = NULL;
            ready(t);
        }
    irq_restore(flags);
}
void down(struct semaphore *s) {
    u64 flags = irq_save();
    while (!s->count)
        park(s);
    s->count--;
    irq_restore(flags);
}
void up(struct semaphore *s) {
    u64 flags = irq_save();
    KASSERT(s->count < UINT32_MAX);
    s->count++;
    broadcast(s);
    irq_restore(flags);
}
bool lock(struct rwlock *l, bool exclusive) {
    u64 flags = irq_save();
    unsigned d = current->depth;
    if (d == 4 || (d && current->held[d - 1]->rank >= l->rank)) {
        violations++;
        irq_restore(flags);
        return false;
    }
    while (l->writer || (exclusive && l->readers))
        park(l);
    if (exclusive)
        l->writer = current;
    else
        l->readers |= 1u << (current - threads);
    current->held[current->depth++] = l;
    acquires++;
    irq_restore(flags);
    return true;
}
bool unlock(struct rwlock *l) {
    u64 flags = irq_save();
    if (!current->depth || current->held[current->depth - 1] != l) {
        violations++;
        irq_restore(flags);
        return false;
    }
    current->depth--;
    if (l->writer)
        l->writer = NULL;
    else
        l->readers &= ~(1u << (current - threads));
    broadcast(l);
    irq_restore(flags);
    return true;
}
void wait_condition(struct condition *c, mutex *m) {
    u64 f = irq_save();
    KASSERT(m->writer == current && unlock(m));
    c->waiters++;
    park(c);
    c->waiters--;
    KASSERT(lock(m, true));
    irq_restore(f);
}
void signal_condition(struct condition *c) {
    if (c->waiters)
        broadcast(c);
}

static struct semaphore finished, start, go;
static mutex guard = {.rank = 1};
static struct rwlock registry = {.rank = 2};
static struct condition changed;
static struct spinlock spin;
static unsigned count, version, spins;
static volatile unsigned lost;
static void competitor(void) {
    for (int i = 0; i < 512; i++) {
        // Intentional stale observation across a context switch.
        unsigned x = lost;
        if (!i) {
            up(&start);
            down(&go);
        }
        yield();
        lost = x + 1;
        KASSERT(lock(&guard, true));
        x = count;
        yield();
        count = x + 1;
        signal_condition(&changed);
        KASSERT(unlock(&guard));
        KASSERT(lock(&registry, true));
        version++;
        KASSERT(unlock(&registry) && lock(&registry, false));
        x = version;
        yield();
        KASSERT(version == x && unlock(&registry));
        u64 f = spin_lock(&spin);
        spins++;
        spin_unlock(&spin, f);
    }
    up(&finished);
}
void sync_test(void) {
    size_t used = heap_used;
    KASSERT(lock(&registry, false) && !lock(&guard, true) && !lock(&registry, true));
    KASSERT(unlock(&registry) && !unlock(&registry));
    KASSERT(lock(&guard, true) && thread_start(competitor) && thread_start(competitor));
    down(&start);
    down(&start);
    up(&go);
    up(&go);
    while (!count)
        wait_condition(&changed, &guard);
    KASSERT(unlock(&guard));
    down(&finished);
    down(&finished);
    sleep_ticks(1);
    reap();
    KASSERT(heap_used == used && lost < 1024 && count == 1024 && spins == 1024 && version == 1024 &&
            blocks);
    log_start("SYNC", "unlocked=");
    serial_number(lost);
    serial_write(" locked=");
    serial_number(count);
    serial_write(" waits=");
    serial_number(blocks);
    serial_write("\n");
}
