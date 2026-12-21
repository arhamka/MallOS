#include "sync.h"
#include "device.h"
#include "vfs.h"
#include "task.h"

static const char *const names[] = {"unused", "new", "ready", "running", "blocked", "zombie"};

static void field(const char *name, u64 value) {
    serial_write(name);
    serial_number(value);
}

void diagnostics(void) {
    u64 flags = irq_save();
    u64 queues[4] = {0}, total = 0;
    for (struct process *p = processes; p < processes + PROCESSES; ++p) {
        if (!p->pid)
            continue;
        log_start("PROC", "pid=");
        serial_number(p->pid);
        field(" parent=", p->parent);
        serial_write(" state=");
        serial_write(names[state_of(p)]);
        field(" run=", p->runtime);
        field(" preempted=", p->preempted);
        serial_write("\n");
    }
    for (struct thread *t = threads; t < threads + THREADS; ++t) {
        if (t->state == UNUSED)
            continue;
        if (t->state == READY && t != idle_thread())
            ++queues[t->level];
        log_start("THREAD", "tid=");
        serial_number(t->id);
        field(" pid=", t->owner ? t->owner->pid : 0);
        serial_write(" state=");
        serial_write(names[t->state]);
        field(" level=", t->level);
        field(" run=", t->run);
        field(" wait=", t->wait + (t->state == READY ? ticks - t->since : 0));
        serial_write("\n");
    }
    log_start("STATS", "pages=");
    serial_number(total_pages);
    field(" allocated=", total_pages - free_pages);
    field(" free=", free_pages);
    field(" heap_bytes=", heap_used);
    field(" ticks=", ticks);
    field(" uptime_ms=", ticks * 1000 / HZ);
    field(" switches=", switches);
    field(" preemptions=", preemptions);
    field(" boosts=", boosts);
    field(" demotions=", demotions);
    field(" idle_ticks=", idle_thread()->run);
    field(" syscalls=", vectors[128]);
    field(" faults=", vectors[14]);
    field(" q0=", queues[0]);
    field(" q1=", queues[1]);
    field(" q2=", queues[2]);
    field(" q3=", queues[3]);
    serial_write("\n");
    log_start("VECTORS", "counts");
    for (unsigned i = 0; i < 256; ++i) {
        if (!vectors[i])
            continue;
        field(" v", i);
        field("=", vectors[i]);
        total += vectors[i];
    }
    field(" total=", total);
    serial_write("\n");
    display_core(ticks, switches, free_pages, vectors[128], vectors[14],
                 queues[0] + queues[1] + queues[2] + queues[3]);
    irq_restore(flags);
}

void service_stats(bool detail) {
    u64 flags = irq_save(), fds = 0, surface = 0, apps = 0, growth = 0;
    for (unsigned i = 0; i < PROCESSES; i++) {
        struct process *p = processes + i;
        if (!p->pid || p->status != -1)
            continue;
        for (int j = 0; j < FD_LIMIT; j++)
            fds += p->fd[j].node != NULL;
        if (p->application) {
            apps++;
            log_start("APP", p->application);
            field(" pid=", p->pid);
            field(" state=", state_of(p));
            serial_write("\n");
        }
        growth += p->brk - 0x10000000;
        if (p->caps & CAP_VIDEO)
            surface += p->brk - 0x10000000 < screen_bytes ? p->brk - 0x10000000 : screen_bytes;
    }
    unsigned mounts = 0;
    for (unsigned i = 1; i < NODE_LIMIT; i++)
        if (nodes[i].parent == nodes) {
            mounts++;
            if (detail) {
                log_start("FS", nodes[i].fs->name);
                serial_write(" /");
                serial_write(nodes[i].meta.name);
                serial_write("\n");
            }
        }
    if (detail)
        for (unsigned i = 0; i < ndevices; i++) {
            struct device *d = devices[i];
            log_start("DRIVER", d->name);
            field(" id=", d->id);
            field(" kind=", d->kind);
            field(" status=", d->status);
            field(" vector=", d->vector);
            field(" units=", d->units);
            field(" reads=", d->reads);
            field(" writes=", d->writes);
            field(" errors=", d->errors);
            serial_write("\n");
        }
    log_start("SERVICES", "devices=");
    serial_number(ndevices);
    field(" keys=", keys);
    field(" pointer=", pointers);
    field(" dropped=", dropped);
    field(" mounts=", mounts);
    field(" descriptors=", fds);
    field(" channels=", channels);
    field(" messages=", messages);
    field(" mappings=", shared_maps);
    field(" locks=", acquires);
    field(" waits=", blocks);
    field(" violations=", violations);
    field(" apps=", apps);
    field(" width=", screen_width);
    field(" height=", screen_height);
    field(" framebuffer=", screen_bytes);
    field(" backbuffer=", surface);
    field(" paints=", updates);
    field(" free=", free_pages);
    field(" heap=", heap_used);
    field(" user_bytes=", growth);
    field(" sockets=", socket_count());
    field(" input_peak=", input_peak);
    serial_write("\n");
    irq_restore(flags);
}
