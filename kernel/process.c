#include "task.h"

// Single CPU. Lifecycle operations run under the scheduler's IRQ exclusion.
// Derive the aggregate state so a sleeping sibling cannot hide a runnable one.
struct process processes[PROCESSES];
static u64 last_pid;

enum state state_of(struct process *p) {
    if (!p->pid) return UNUSED;
    enum state state = NEW;
    for (struct thread *t = threads; t < threads+THREADS; ++t) {
        if (t->owner != p) continue;
        if (t->state == RUNNING) return RUNNING;
        if (t->state == READY) state = READY;
        else if (t->state == BLOCKED && state != READY) state = BLOCKED;
    }
    return state == NEW && p->status != -1 ? ZOMBIE : state;
}

struct process *process_new(struct process *parent, u64 caps) {
    if (last_pid == UINT64_MAX) return NULL;
    for (struct process *p = processes; p < processes+PROCESSES; ++p) {
        if (p->pid) continue;
        u64 space = space_new();
        if (!space) break;
        *p = (struct process){.pid=++last_pid, .space=space, .status=-1,
            .parent=parent ? parent->pid : 0, .uid=parent ? parent->uid : 1000,
            .caps=parent ? caps & parent->caps : caps, .role="demo", .brk=0x10000000};
        return p;
    }
    return NULL;
}

void terminate(struct process *p, int status) {
    KASSERT(p->pid && p->status == -1 && status >= 0);
    p->status = status;
    for (struct thread *t = threads; t < threads+THREADS; ++t)
        if (t->owner == p) t->state = ZOMBIE;
    for (struct process *q = processes; q < processes+PROCESSES; ++q)
        if (q->parent == p->pid) q->parent = 0;
}

bool collect(u64 parent, u64 pid, int *status) {
    if (!pid || !status) return false;
    for (struct process *p = processes; p < processes+PROCESSES; ++p) {
        if (p->pid != pid || p->parent != parent || state_of(p) != ZOMBIE ||
            current->owner == p) continue;
        reap();
        space_drop(p->space);
        *status = p->status;
        memset(p,0,sizeof(*p));
        return true;
    }
    return false;
}

static void lifecycle(void) {
    irq_save();
    struct process *p = current->owner;
    KASSERT(state_of(p) == RUNNING && root() == p->space);
    sleep_ticks(10);
    terminate(p,42);
}

void process_test(void) {
    u64 before = free_pages, used = heap_used;
    struct process *p = process_new(NULL,CAP_OUTPUT);
    KASSERT(p && state_of(p) == NEW);
    u64 pid = p->pid;
    struct thread *t = thread_start(lifecycle);
    KASSERT(t);
    t->owner = p;
    KASSERT(state_of(p) == READY);
    int status;
    KASSERT(!collect(0,pid,&status));
    sleep_ticks(2);
    KASSERT(state_of(p) == BLOCKED);
    sleep_ticks(16);
    KASSERT(state_of(p) == ZOMBIE && !collect(pid,pid,&status));
    KASSERT(collect(0,pid,&status) && status == 42 && !collect(0,pid,&status));
    p = process_new(NULL,0);
    KASSERT(p && p->pid > pid);
    for (int i = 1; i < PROCESSES; ++i) {
        struct process *q = process_new(p,CAP_OUTPUT);
        KASSERT(q && q->pid > processes[i-1].pid && !q->caps);
    }
    KASSERT(!process_new(NULL,0));
    for (int i = PROCESSES-1; i >= 0; --i) {
        terminate(&processes[i],9);
        KASSERT(collect(i ? p->pid : 0, processes[i].pid,&status) && status == 9);
    }
    KASSERT(free_pages == before && heap_used == used);
    log_start("PASS", "Process lifecycle ownership and limits\n");
}
