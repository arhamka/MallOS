#include "task.h"
#include "duration.h"

struct thread threads[THREADS], *current;
static u64 next_id;
u64 switches, preemptions, boosts, demotions;
static struct thread *idle;
static u64 sequence;
static unsigned quantum[4];
enum { FCFS=1, RR=2, LAB_MLFQ=3 };
static unsigned policy;
static u64 started,longest[THREADS];
static bool feedback(void) { return !policy || policy==LAB_MLFQ; }

static bool configure(const unsigned values[4]) {
    for (unsigned i = 0; i < 4; ++i)
        if (!values[i] || values[i] > 64) return false;
    memcpy(quantum,values,sizeof(quantum));
    return true;
}
enum { BOOST = 64 };

void ready(struct thread *t) {
    t->state = READY;
    t->since = ticks;
    t->stamp = ++sequence;
}

void sleep_ticks(u64 n) {
    u64 flags = irq_save();
    current->wake = ticks+n;
    current->state = BLOCKED;
    yield();
    irq_restore(flags);
}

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

// Build an unpublished frame under IRQ exclusion, then fill the entry
// registers before making the thread visible to the scheduler.
static struct thread *reserve(void) {
    struct thread *t = threads+1;
    while (t < threads+THREADS && t->state != UNUSED) ++t;
    if (t == threads+THREADS || next_id == UINT64_MAX || !(t->stack = kmalloc(STACK))) {
        return NULL;
    }
    t->id = ++next_id;
    u64 top = (u64)t->stack+STACK;
    struct frame *f = t->frame = (void *)(top-sizeof(*f));
    memset(f,0,sizeof(*f));
    t->state = NEW;
    f->rsp = top-8;
    f->cs = 8;
    f->ss = 16;
    f->ds = f->es = 16;
    f->flags = 0x202;
    t->fx[0] = 0x7f;
    t->fx[1] = 3;
    t->fx[25] = 0x1f;
    t->fx[24] = 0x80;
    t->level = 2;
    return t;
}

struct thread *thread_start(void (*entry)(void)) {
    if (!entry) return NULL;
    u64 flags = irq_save();
    struct thread *t = reserve();
    if (t) {
        t->frame->rip = (u64)trampoline;
        t->frame->rdi = (u64)entry;
        ready(t);
    }
    irq_restore(flags);
    return t;
}

// Called with interrupts masked, only after leaving the dead thread's stack.
void reap(void) {
    for (struct thread *t = threads+1; t < threads+THREADS; ++t) {
        if (t == current || t->state != ZOMBIE) continue;
        for (u64 i = 0; i < t->stack_pages; i++)
            KASSERT(page_drop(t->owner->space,t->user_stack + i*PAGE));
        KASSERT(kfree(t->stack));
        memset(t,0,sizeof(*t));
    }
}

// Four logical FIFO queues indexed by level. A bounded scan lets a boost
// merge queues in service order without moving blocked or dying threads.
static struct thread *pick(void) {
    struct thread *best = idle;
    for (struct thread *t = threads; t < threads+THREADS; ++t) {
        if (t->state != READY || t == idle) continue;
        if (best == idle || (feedback() && t->level != best->level ?
                            t->level < best->level : t->stamp < best->stamp)) best = t;
    }
    return best;
}

// Timer wakeups can repeatedly cut the same thread's last slice short.
// Merge boosted queues by service in the last interval, retaining FIFO
// ties. Requeue the interrupted thread before ranking it with its peers.
static void boost_queues(void) {
    struct thread *order[THREADS];
    unsigned n = 0;
    for (struct thread *t = threads; t < threads+THREADS; ++t) {
        if (t == idle || t->state == UNUSED || t->state == ZOMBIE) continue;
        t->level = t->slice = 0;
        t->recent_service = t->run - t->boost_start;
        t->boost_start = t->run;
        if (t->state != READY) continue;
        unsigned j = n++;
        while (j) {
            struct thread *prev = order[j-1];
            if (prev->recent_service < t->recent_service ||
                (prev->recent_service == t->recent_service && prev->stamp < t->stamp)) break;
            order[j] = prev;
            --j;
        }
        order[j] = t;
    }
    for (unsigned i = 0; i < n; ++i) order[i]->stamp = ++sequence;
    ++boosts;
}

static bool timer(void) {
    // During boot the test runner must resume within a boost interval
    // after its requested wakeup, even under a continuously runnable load.
    if (threads->state == BLOCKED && threads->wake && ticks > threads->wake+BOOST)
        panic("scheduler deadlock waiting for wakeup");
    if (threads->state == READY && ticks-threads->since > 2*BOOST)
        panic("scheduler deadlock waiting for dispatch");
    if (policy && ticks-started>1500) panic("lab workload deadline");
    ++current->run;
    if (current->owner) ++current->owner->runtime;
    bool rotate = false;
    if (policy==RR && current!=idle && ++current->slice>=4) {
        current->slice=0;
        rotate=true;
    }
    if (feedback() && current != idle && ++current->slice >= quantum[current->level]) {
        if (current->level < 3) {
            ++current->level;
            ++demotions;
        }
        current->slice = 0;
        rotate = true;
    }
    bool boost = feedback() && ticks%BOOST == 0;
    for (struct thread *t = threads; t < threads+THREADS; ++t) {
        if (t->state == BLOCKED && t->wake && ticks >= t->wake) {
            t->wake = 0;
            ready(t);
        }
    }
    struct thread *best = pick();
    return rotate || boost || (best != idle && (current == idle || (feedback() && best->level < current->level)));
}

struct frame *schedule(struct frame *f) {
    if (f->vector == 32 && (!idle || !timer())) return f;
    reap();
    current->frame = f;
    if (current->state == RUNNING) ready(current);
    if (policy==RR && current->state==BLOCKED) current->slice=0;
    if (feedback() && f->vector == 32 && ticks%BOOST == 0) boost_queues();
    struct thread *next = pick();
    if (!next) panic("scheduler deadlock before idle initialization");
    KASSERT(next && next->state == READY);
    if (policy && ticks-next->since>longest[next-threads])
        longest[next-threads]=ticks-next->since;
    next->wait += ticks-next->since;
    if (current != next && f->vector == 32 && current != idle) {
        ++preemptions;
        if (current->owner) ++current->owner->preempted;
    }
    if (current != next) {
        ++switches;
        __asm__ volatile("fxsave64 %0" : "=m"(current->fx));
        current = next;
        u64 space = next->owner ? next->owner->space : kernel_root;
        if (space != root()) activate(space);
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
    current->level = 2;
    current->id = ++next_id;
    current->state = RUNNING;
    size_t initial = heap_used;
    struct thread *a = thread_start(worker), *b = thread_start(worker);
    KASSERT(a && b && a->id != b->id && !thread_start(NULL));
    a->state = BLOCKED;
    yield();
    KASSERT(a->state == BLOCKED && !finished);
    ready(a);
    while (finished < 2) yield();
    reap();
    KASSERT(initial == heap_used && switches >= 20000);
    for (unsigned i = 1; i < THREADS; ++i) KASSERT(thread_start(worker));
    KASSERT(!thread_start(worker));
    for (unsigned i = 1; i < THREADS; ++i) threads[i].state = ZOMBIE;
    reap();
    KASSERT(initial == heap_used);
    log_start("PASS", "Thread stacks registers and cleanup\n");
}

static void idle_loop(void) {
    for (;;) __asm__ volatile("sti; hlt");
}

static volatile u64 until;
static volatile unsigned completed;
static u64 service[THREADS];
static void burn(void) {
    volatile u64 id = current->id;
    while (ticks < until) KASSERT(current->id == id);
    irq_save();
    service[current-threads] = current->run;
    ++completed;
}

// Keep a higher level continuously busy until a boost lets the oldest
// background thread run. Without boosting it must miss this deadline.
static volatile u64 admitted;
static void background(void) {
    admitted = ticks;
}

static void pressure(void) {
    while (!admitted && ticks < until) __asm__ volatile("hlt");
}

static void starvation_test(void) {
    // Keep the runner's IRQs masked from the alignment calculation
    // through publication of both threads and their final priorities.
    // sleep_ticks switches frames, so idle and workers retain IRQs.
    u64 flags = irq_save();
    sleep_ticks(BOOST-ticks%BOOST);
    u64 start = ticks;
    KASSERT(start%BOOST == 0);
    until = start+BOOST+8;
    struct thread *high = thread_start(pressure), *low = thread_start(background);
    KASSERT(high && low);
    high->level = 0;
    low->level = 3;
    // Sample the first dispatch, before a queued PIT interrupt can preempt
    // the probe between IRET and its first instruction. The probe only
    // stores ticks and returns to the exit trampoline. Keep the pressure
    // thread interruptible and the admission deadline unchanged.
    low->frame->flags &= ~(1ULL << 9);
    KASSERT(configure((unsigned[]){64,4,4,8}));
    sleep_ticks(BOOST+12);
    reap();
    KASSERT(configure((unsigned[]){1,2,4,8}));
    irq_restore(flags);
    log_start("MLFQ","boost wait=");
    serial_number(admitted-start);
    serial_write("\n");
    KASSERT(admitted >= start+BOOST && admitted <= start+BOOST+2);
}

void scheduler_test(void) {
    KASSERT(configure((unsigned[]){1,2,4,8}));
    KASSERT(!configure((unsigned[]){1,2,0,8}) && quantum[2] == 4);
    idle = thread_start(idle_loop);
    KASSERT(idle);
    sleep_ticks(4);
    KASSERT(idle->run >= 4);
    size_t initial = heap_used;
    u64 flags = irq_save();
    u64 start = ticks;
    until = start+STRESS_TICKS;
    struct thread *a = thread_start(burn), *b = thread_start(burn), *c = thread_start(burn);
    KASSERT(a && b && c);
    a->level = b->level = 0;
    c->level = 3;
    current->level = 0;
    sleep_ticks(2);
    KASSERT(ticks-start <= 10);
    irq_restore(flags);
    while (completed != 3) {
        sleep_ticks(16);
        display_stage(NULL,ticks);
    }
    reap();
    KASSERT(heap_used == initial && boosts >= 18 && demotions >= 100 && preemptions >= 150);
    log_start("MLFQ","duration=");
    serial_number(STRESS_TICKS);
    for (int i = 2; i <= 4; ++i) {
        serial_write(" run=");
        serial_number(service[i]);
    }
    serial_write("\n");
    for (int i = 2; i <= 4; ++i)
        KASSERT(service[i] > STRESS_TICKS/4 && service[i] < STRESS_TICKS*5/12);
    starvation_test();
    KASSERT(heap_used == initial);
    log_start("PASS", "Preemptive MLFQ fairness boosts and idle\n");
}

// Lab-only boot. No services or user processes are scheduled under FCFS/RR.
struct demand { unsigned bursts, cpu, sleep, level; };
static const struct demand workloads[][6]={
    {{1,60,0,2},{1,60,0,2},{1,60,0,2},{1,60,0,2},{1,60,0,2},{1,60,0,2}},
    {{1,144,0,3},{1,96,0,2},{1,6,0,2},{8,2,9,2},{12,1,6,1},{6,1,14,0}},
    {{10,2,18,2},{9,1,14,2},{7,2,12,2},{5,2,9,2},{8,1,16,1},{6,1,11,0}}
};
struct observation {
    struct thread *worker;
    const struct demand *d;
    u64 first, finish, service, waiting, longest;
};
static struct observation results[6];
static unsigned left;
static void run_demand(void) {
    unsigned i=0;
    while (i<6 && results[i].worker!=current) i++;
    KASSERT(i<6);
    struct observation *r=results+i;
    const struct demand *d=r->d;
    r->first=ticks-started;
    for (unsigned part=1;part<=d->bursts;part++) {
        while (*(volatile u64 *)&current->run < part*d->cpu)
            __asm__ volatile("pause" ::: "memory");
        irq_save();
        if (part<d->bursts) {
            sleep_ticks(d->sleep);
            __asm__ volatile("sti" ::: "memory");
        }
    }
    r->finish=ticks-started;
    r->service=current->run;
    r->waiting=current->wait;
    r->longest=longest[current-threads];
    KASSERT(r->service==d->bursts*d->cpu);
    KASSERT(r->finish==r->service+r->waiting+(d->bursts-1)*d->sleep);
    if (!--left) ready(threads);
}
static void metric(const char *key,u64 v) { serial_write(key); serial_number(v); }
void scheduler_lab(unsigned mode) {
    KASSERT(mode>=1 && mode<=3);
    irq_save();
    u64 initial=heap_used;
    for (unsigned w=0;w<3;w++) {
        sleep_ticks(BOOST-ticks%BOOST);
        KASSERT(!(ticks%BOOST));
        memset(longest,0,sizeof(longest));
        started=ticks;
        u64 prior=switches,rest=idle->run;
        policy=mode;
        left=6;
        for (unsigned i=0;i<6;i++) {
            struct thread *t=thread_start(run_demand);
            KASSERT(t);
            t->level=workloads[w][i].level;
            results[i]=(struct observation){.worker=t,.d=workloads[w]+i};
        }
        // The last job wakes the supervisor. The PIT enforces a deadline.
        current->state=BLOCKED;
        current->wake=0;
        yield();
        policy=0;
        reap();
        KASSERT(!left && heap_used==initial);
        log_start("LAB","mode=");
        serial_number(mode);
        metric(" workload=",w);
        metric(" ticks=",ticks-started);
        metric(" idle=",idle->run-rest);
        metric(" switches=",switches-prior);
        serial_write("\n");
        for (unsigned i=0;i<6;i++) {
            const struct observation *r=results+i;
            log_start("JOB","id=");
            serial_number(i);
            metric(" response=",r->first);
            metric(" finish=",r->finish);
            metric(" service=",r->service);
            metric(" wait=",r->waiting);
            metric(" maxgap=",r->longest);
            serial_write("\n");
        }
    }
    log_start("PASS","Scheduler comparison complete\n");
}

// Called with interrupts disabled. A vacant guard page separates user stacks.
struct thread *user_thread(struct process *p, u64 ip, u64 arg) {
    if (p->status != -1 || !translate(p->space,ip,USER|EXEC)) return NULL;
    struct thread *t = reserve();
    if (!t) return NULL;
    u64 stack = 0x70000000ULL + (t-threads)*17*PAGE;
    u64 pages = p->caps & CAP_PRIVATE ? 16 : 1;
    while (t->stack_pages < pages && page_new(p->space, stack+t->stack_pages*PAGE, USER|WRITE))
        t->stack_pages++;
    if (t->stack_pages != pages) {
        while (t->stack_pages)
            KASSERT(page_drop(p->space, stack + --t->stack_pages*PAGE));
        KASSERT(kfree(t->stack));
        memset(t,0,sizeof(*t));
        return NULL;
    }
    t->owner = p;
    t->user_stack = stack;
    struct frame *f = t->frame;
    f->rip = ip;
    f->rdi = arg;
    f->rsp = stack+pages*PAGE-8;
    f->cs = 0x23;
    f->ss = f->ds = f->es = 0x1b;
    ready(t);
    return t;
}
struct thread *idle_thread(void) { return idle; }
