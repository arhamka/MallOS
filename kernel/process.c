#include "sync.h"

// Single CPU. Lifecycle operations run under the scheduler's IRQ exclusion.
// Derive the aggregate state so a sleeping sibling cannot hide a runnable one.
struct process processes[PROCESSES];
static u64 last_pid;

enum state state_of(struct process *p) {
    if (!p->pid)
        return UNUSED;
    enum state state = NEW;
    for (struct thread *t = threads; t < threads + THREADS; ++t) {
        if (t->owner != p)
            continue;
        if (t->state == RUNNING)
            return RUNNING;
        if (t->state == READY)
            state = READY;
        else if (t->state == BLOCKED && state != READY)
            state = BLOCKED;
    }
    return state == NEW && p->status != -1 ? ZOMBIE : state;
}

struct process *process_new(struct process *parent, u64 caps) {
    if (last_pid == UINT64_MAX)
        return NULL;
    for (struct process *p = processes; p < processes + PROCESSES; ++p) {
        if (p->pid)
            continue;
        u64 space = space_new();
        if (!space)
            break;
        *p = (struct process){.pid = ++last_pid,
                              .space = space,
                              .status = -1,
                              .parent = parent ? parent->pid : 0,
                              .uid = parent ? parent->uid : 1000,
                              .caps = parent ? caps & parent->caps : caps,
                              .role = "demo",
                              .brk = 0x10000000};
        return p;
    }
    return NULL;
}

void terminate(struct process *p, int status) {
    KASSERT(p->pid && p->status == -1 && status >= 0);
    p->status = status;
    release_sockets(p);
    disconnect(p);
    memset(p->fd, 0, sizeof(p->fd));
    for (struct thread *t = threads; t < threads + THREADS; ++t)
        if (t->owner == p)
            t->state = ZOMBIE;
    for (struct process *q = processes; q < processes + PROCESSES; ++q)
        if (q->parent == p->pid)
            q->parent = 0;
}

bool collect(u64 parent, u64 pid, int *status) {
    if (!pid || !status)
        return false;
    for (struct process *p = processes; p < processes + PROCESSES; ++p) {
        if (p->pid != pid || p->parent != parent || state_of(p) != ZOMBIE || current->owner == p)
            continue;
        reap();
        for (int i = 0; i < FD_LIMIT; i++)
            KASSERT(!p->fd[i].node);
        space_drop(p->space);
        if (p->parent) {
            log_start("EXIT", "pid=");
            serial_number(p->pid);
            serial_write(" status=");
            serial_number(p->status);
            serial_write(" ticks=");
            serial_number(p->runtime);
            serial_write(" preempted=");
            serial_number(p->preempted);
            serial_write("\n");
        }
        *status = p->status;
        memset(p, 0, sizeof(*p));
        return true;
    }
    return false;
}

// The test parent must observe a real blocked child even if timer
// interrupts preempt the trampoline before its first instruction.
static struct semaphore entered, resume_child, sleeping;
static void lifecycle(void) {
    irq_save();
    struct process *p = current->owner;
    KASSERT(state_of(p) == RUNNING && root() == p->space);
    up(&entered);
    down(&resume_child);
    u64 start = ticks;
    up(&sleeping);
    sleep_ticks(10);
    KASSERT(ticks - start >= 10);
    terminate(p, 42);
}

void process_test(void) {
    u64 before = free_pages, used = heap_used;
    struct process *p = process_new(NULL, CAP_OUTPUT);
    KASSERT(p && state_of(p) == NEW);
    u64 pid = p->pid;
    u64 flags = irq_save();
    struct thread *t = thread_start(lifecycle);
    KASSERT(t);
    t->owner = p;
    KASSERT(state_of(p) == READY);
    int status;
    KASSERT(!collect(0, pid, &status));
    down(&entered);
    sleep_ticks(2);
    KASSERT(state_of(p) == BLOCKED && t->waiting == &resume_child);
    up(&resume_child);
    down(&sleeping);
    sleep_ticks(16);
    KASSERT(state_of(p) == ZOMBIE && !collect(pid, pid, &status));
    KASSERT(collect(0, pid, &status) && status == 42 && !collect(0, pid, &status));
    irq_restore(flags);
    p = process_new(NULL, 0);
    KASSERT(p && p->pid > pid);
    for (int i = 1; i < PROCESSES; ++i) {
        struct process *q = process_new(p, CAP_OUTPUT);
        KASSERT(q && q->pid > processes[i - 1].pid && !q->caps);
    }
    KASSERT(!process_new(NULL, 0));
    for (int i = PROCESSES - 1; i >= 0; --i) {
        terminate(&processes[i], 9);
        KASSERT(collect(i ? p->pid : 0, processes[i].pid, &status) && status == 9);
    }
    KASSERT(free_pages == before && heap_used == used);
    log_start("PASS", "Process lifecycle ownership and limits\n");
}

// No direct user dereference. The caller holds IRQ exclusion across the copy
// and publishes nothing on failure, even after a valid prefix.
bool copy_user(struct process *p, void *dst, u64 src, size_t len) {
    if (src < PAGE || src >= UEND || len > UEND - src)
        return false;
    while (len) {
        u64 phys = translate(p->space, src, USER);
        if (!phys)
            return false;
        size_t chunk = PAGE - src % PAGE;
        if (chunk > len)
            chunk = len;
        memcpy(dst, (void *)(phys + hhdm), chunk);
        src += chunk;
        dst = (u8 *)dst + chunk;
        len -= chunk;
    }
    return true;
}

void isolation_test(void) {
    u64 before = free_pages;
    struct process *a = process_new(NULL, 0), *b = process_new(NULL, 0);
    KASSERT(a && b);
    u64 x = 0x400000;
    KASSERT(!page_new(a->space, x, USER | WRITE | EXEC) && !page_new(a->space, KBASE, USER));
    KASSERT(page_new(a->space, x, USER | WRITE) && page_new(b->space, x, USER | WRITE));
    KASSERT(translate(a->space, x, USER) != translate(b->space, x, USER));
    KASSERT(!translate(b->space, (u64)isolation_test, USER));
    volatile u64 *ptr = (void *)x;
    activate(a->space);
    *ptr = 77;
    activate(b->space);
    KASSERT(!*ptr);
    *ptr = 99;
    activate(a->space);
    KASSERT(*ptr == 77);
    activate(kernel_root);
    u8 bytes[2];
    KASSERT(!copy_user(a, bytes, x + PAGE - 1, 2) && !copy_user(a, bytes, UEND - 1, 2));
    KASSERT(page_new(a->space, x + PAGE, USER) && copy_user(a, bytes, x + PAGE - 1, 2));
    KASSERT(!translate(b->space, x + PAGE, USER) && !translate(a->space, x + PAGE, WRITE));
    int status;
    terminate(a, 0);
    terminate(b, 0);
    KASSERT(collect(0, a->pid, &status) && collect(0, b->pid, &status) && before == free_pages);
    log_start("PASS", "Private address spaces and user ranges\n");
}

bool store_user(struct process *p, u64 va, const void *src, size_t size) {
    if (va < PAGE || va >= UEND || size > UEND - va)
        return false;
    for (u64 page = va & ~(PAGE - 1); page < va + size; page += PAGE)
        if (!translate(p->space, page, USER | WRITE))
            return false;
    while (size && src) {
        size_t n = PAGE - va % PAGE;
        if (n > size)
            n = size;
        memcpy((void *)(hhdm + translate(p->space, va, USER | WRITE)), src, n);
        src = (const u8 *)src + n;
        size -= n;
        va += n;
    }
    return true;
}
