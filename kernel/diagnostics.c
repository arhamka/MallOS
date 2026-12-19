#include "task.h"

static const char *const names[] = {"unused","new","ready","running","blocked","zombie"};

static void field(const char *name, u64 value) {
    serial_write(name);
    serial_number(value);
}

void diagnostics(void) {
    u64 flags = irq_save();
    u64 queues[4] = {0}, total = 0;
    for (struct process *p = processes; p < processes+PROCESSES; ++p) {
        if (!p->pid) continue;
        log_start("PROC","pid=");
        serial_number(p->pid);
        field(" parent=",p->parent);
        serial_write(" state=");
        serial_write(names[state_of(p)]);
        field(" run=",p->runtime);
        field(" preempted=",p->preempted);
        serial_write("\n");
    }
    for (struct thread *t = threads; t < threads+THREADS; ++t) {
        if (t->state == UNUSED) continue;
        if (t->state == READY && t != idle_thread()) ++queues[t->level];
        log_start("THREAD","tid=");
        serial_number(t->id);
        field(" pid=",t->owner ? t->owner->pid : 0);
        serial_write(" state=");
        serial_write(names[t->state]);
        field(" level=",t->level);
        field(" run=",t->run);
        field(" wait=",t->wait+(t->state == READY ? ticks-t->since : 0));
        serial_write("\n");
    }
    log_start("STATS","pages=");
    serial_number(total_pages);
    field(" allocated=",total_pages-free_pages);
    field(" free=",free_pages);
    field(" heap_bytes=",heap_used);
    field(" ticks=",ticks);
    field(" uptime_ms=",ticks*1000/HZ);
    field(" switches=",switches);
    field(" preemptions=",preemptions);
    field(" boosts=",boosts);
    field(" demotions=",demotions);
    field(" idle_ticks=",idle_thread()->run);
    field(" syscalls=",vectors[128]);
    field(" faults=",vectors[14]);
    field(" q0=",queues[0]);
    field(" q1=",queues[1]);
    field(" q2=",queues[2]);
    field(" q3=",queues[3]);
    serial_write("\n");
    log_start("VECTORS","counts");
    for (unsigned i = 0; i < 256; ++i) {
        if (!vectors[i]) continue;
        field(" v",i);
        field("=",vectors[i]);
        total += vectors[i];
    }
    field(" total=",total);
    serial_write("\n");
    display_core(ticks,switches,free_pages,vectors[128],vectors[14],
                 queues[0]+queues[1]+queues[2]+queues[3]);
    irq_restore(flags);
}
