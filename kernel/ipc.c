#include "sync.h"
#define SHARED_VA 0x20000000
struct message {
    unsigned len;
    u8 data[64];
};
struct channel {
    u64 name, uid, frame;
    struct process *owner;
    unsigned refs, head, count, first, bytes;
    bool closed;
    u64 flags;
    struct message queue[8];
    u8 pipe[256];
};
static struct channel pool[8];
u64 channels, messages, shared_maps;
static u64 delivered;

void disconnect(struct process *p) {
    struct channel *c = p->channel;
    if (!c)
        return;
    if (translate(p->space, SHARED_VA, USER))
        shared_maps--;
    c->closed = true;
    broadcast(c);
    p->channel = NULL;
    if (!--c->refs) {
        channels--;
        messages -= c->count;
        if (c->frame)
            KASSERT(frame_free(c->frame));
        memset(c, 0, sizeof(*c));
    }
}
static long connect(struct process *p, u64 name, bool create) {
    if (!name || p->channel)
        return INVALID;
    struct channel *slot = NULL;
    for (struct channel *c = pool; c < pool + 8; c++) {
        if (!c->refs) {
            slot = c;
            continue;
        }
        if (c->name != name || c->uid != p->uid)
            continue;
        if (create || c->closed || c->refs == 2)
            return BUSY;
        if (c->owner->pid != p->parent)
            return DENIED;
        c->refs++;
        p->channel = c;
        broadcast(c);
        return 0;
    }
    if (!create)
        return MISSING;
    if (!slot)
        return FULL;
    *slot = (struct channel){.owner = p, .uid = p->uid, .name = name, .refs = 1};
    p->channel = slot;
    channels++;
    return 0;
}
long ipc(struct frame *f) {
    struct process *p = current->owner;
    struct channel *c = p->channel;
    u64 a = f->rdi, n = f->rsi;
    if (f->rax == CONNECT)
        return n > 1 ? INVALID : connect(p, a, n);
    if (!c)
        return DENIED;
    if (f->rax == SHARE) {
        if (c->closed)
            return IO_ERROR;
        if (translate(p->space, SHARED_VA, USER))
            return SHARED_VA;
        if (!c->frame) {
            if (!(c->frame = frame_alloc()))
                return NO_MEMORY;
            memset((void *)(c->frame + hhdm), 0, PAGE);
        }
        if (!page_share(p->space, SHARED_VA, c->frame))
            return NO_MEMORY;
        shared_maps++;
        return SHARED_VA;
    }
    if (f->rax == SIGNAL || f->rax == OBSERVE) {
        if (!a || a > 0x7fffffff)
            return INVALID;
        if (f->rax == SIGNAL) {
            if (c->closed)
                return IO_ERROR;
            c->flags |= a;
            broadcast(c);
            return 0;
        }
        while (!(c->flags & a) && !c->closed)
            park(c);
        u64 result = c->flags & a;
        c->flags &= ~a;
        return result ? (long)result : IO_ERROR;
    }
    if (!n || n > 64)
        return INVALID;
    u8 tmp[64];
    if (f->rax == SEND || f->rax == PIPE_PUSH) {
        if (!copy_user(p, tmp, a, n))
            return BAD_ADDRESS;
        while (!c->closed && (f->rax == SEND ? c->count == 8 : c->bytes + n > 256))
            park(c);
        if (c->closed)
            return IO_ERROR;
        if (f->rax == SEND) {
            struct message *m = &c->queue[(c->head + c->count++) % 8];
            memcpy(m->data, tmp, n);
            m->len = n;
            messages++;
        } else
            for (unsigned i = 0; i < n; i++)
                c->pipe[(c->first + c->bytes++) % 256] = tmp[i];
    } else if (f->rax == RECEIVE) {
        if (!store_user(p, a, NULL, n))
            return BAD_ADDRESS;
        while (!c->count && !c->closed)
            park(c);
        if (!c->count)
            return IO_ERROR;
        struct message *m = c->queue + c->head;
        if (n < m->len)
            return FULL;
        n = m->len;
        if (!store_user(p, a, m->data, n))
            return BAD_ADDRESS;
        c->head = (c->head + 1) % 8;
        c->count--;
        messages--;
        delivered++;
    } else {
        if (!store_user(p, a, NULL, n))
            return BAD_ADDRESS;
        while (!c->bytes && !c->closed)
            park(c);
        if (!c->bytes)
            return 0;
        if (n > c->bytes)
            n = c->bytes;
        for (unsigned i = 0; i < n; i++)
            tmp[i] = c->pipe[(c->first + i) % 256];
        if (!store_user(p, a, tmp, n))
            return BAD_ADDRESS;
        c->first = (c->first + n) % 256;
        c->bytes -= n;
    }
    broadcast(c);
    return n;
}
void ipc_check(void) {
    KASSERT(!channels && !messages && !shared_maps && delivered == 1024);
    log_start("PASS", "IPC delivered=");
    serial_number(delivered);
    serial_write("\n");
}
