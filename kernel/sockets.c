#include "net.h"
#include "task.h"
#include "lwip/tcp.h"
#include <string.h>

enum { COUNT = 32 };
struct endpoint {
    struct process *owner;
    struct tcp_pcb *pcb;
    struct endpoint *listener;
    u64 id;
    unsigned timeout, length, interface;
    bool connected, listening, connecting, eof, shutdown, bound, failed;
    u8 bytes[TCP_WND];
};
static struct endpoint sockets[COUNT];
static u64 last_id;

unsigned socket_count(void) {
    unsigned n=0;
    for (unsigned i=0;i<COUNT;i++) n+=sockets[i].owner!=NULL;
    return n;
}

static struct endpoint *reserve(struct process *p) {
    for (unsigned i = 0; i < COUNT; i++)
        if (!sockets[i].owner && last_id < INT64_MAX) {
            sockets[i].owner = p;
            sockets[i].id = ++last_id;
            return &sockets[i];
        }
    return NULL;
}
static void failed(void *arg, err_t error) {
    (void)error;
    struct endpoint *s = arg;
    s->pcb = NULL;
    s->failed = true;
    if (s->listener)
        memset(s, 0, sizeof(*s));
}
static void detach(struct tcp_pcb *pcb) {
    tcp_arg(pcb, NULL);
    tcp_recv(pcb, NULL);
    tcp_err(pcb, NULL);
}
static err_t incoming(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t error) {
    struct endpoint *s = arg;
    if (!p) {
        s->eof = true;
        if (s->shutdown) {
            detach(pcb);
            s->pcb = NULL;
        }
        return ERR_OK;
    }
    if (error || p->tot_len > sizeof(s->bytes) - s->length)
        return ERR_MEM;
    s->length += pbuf_copy_partial(p, s->bytes+s->length, p->tot_len, 0);
    pbuf_free(p);
    return ERR_OK;
}
static err_t established(void *arg, struct tcp_pcb *pcb, err_t err) {
    struct endpoint *s = arg;
    if (err)
        return err;
    s->connecting = false;
    s->connected = true;
    s->pcb = pcb;
    tcp_arg(pcb, s);
    tcp_recv(pcb, incoming);
    tcp_err(pcb, failed);
    tcp_nagle_disable(pcb);
    return ERR_OK;
}
static err_t accept_peer(void *arg, struct tcp_pcb *pcb, err_t err) {
    struct endpoint *listener = arg;
    if (!pcb || err)
        return ERR_VAL;
    struct endpoint *s = reserve(listener->owner);
    if (!s) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    s->interface=listener->interface;
    s->listener = listener;
    tcp_backlog_delayed(pcb);
    return established(s, pcb, 0);
}
static void release(struct endpoint *s) {
    struct tcp_pcb *pcb = s->pcb;
    if (s->listening) {
        for (unsigned i = 0; i < COUNT; i++)
            if (sockets[i].listener == s)
                release(&sockets[i]);
        tcp_arg(pcb, NULL);
        tcp_accept(pcb, NULL);
        tcp_close(pcb);
    } else if (pcb) {
        detach(pcb);
        if (s->connecting || tcp_close(pcb) != ERR_OK)
            tcp_abort(pcb);
    }
    memset(s, 0, sizeof(*s));
}
void release_sockets(struct process *p) {
    for (unsigned i = 0; i < COUNT; i++)
        if (sockets[i].owner == p)
            release(&sockets[i]);
}

static bool port_ok(u64 port) {
    return port >= 1024 && port <= 65535;
}
static long operate(struct endpoint *s, struct frame *f) {
    u64 a = f->rsi, n = f->rdx;
    struct tcp_pcb *pcb = s->pcb;
    if (s->failed)
        return IO_ERROR;
    switch (f->rax) {
    case SOCK_TIMEOUT:
        if (a > 60*HZ)
            return INVALID;
        s->timeout = a;
        return 0;
    case SOCK_BIND: {
        if (s->bound || s->connected || s->connecting || !port_ok(a))
            return INVALID;
        // SOCK_BIND is a two-register ABI. Port 9000 is reserved for Core eth1.
        n = a==9000;
        if (n && (!(s->owner->caps & CAP_SERVER) || network_card(1)->status!=ONLINE))
            return INVALID;
        ip_addr_t local;
        IP4_ADDR(&local,10,77+n,0,n ? 1 : network_mac(0)[5]);
        s->interface=n;
        if (tcp_bind(pcb, &local, a))
            return BUSY;
        s->bound = true;
        return 0;
    }
    case SOCK_LISTEN:
        if (!s->bound || s->listening || s->connected || s->connecting || !a || a > 16)
            return INVALID;
        pcb = tcp_listen_with_backlog(pcb, a);
        if (!pcb)
            return NO_MEMORY;
        s->listening = true;
        s->pcb = pcb;
        tcp_arg(pcb, s);
        tcp_accept(pcb, accept_peer);
        return 0;
    case SOCK_ACCEPT:
        if (!s->listening)
            return INVALID;
        for (unsigned i = 0; i < COUNT; i++) {
            struct endpoint *child = &sockets[i];
            if (child->listener != s)
                continue;
            child->listener = NULL;
            tcp_backlog_accepted(child->pcb);
            return child->id;
        }
        return AGAIN;
    case SOCK_CONNECT: {
        if (s->listening || a != 1 || !port_ok(n))
            return INVALID;
        if (s->connecting || s->connected) {
            if (!pcb || n != pcb->remote_port)
                return INVALID;
            return s->connected ? 0 : AGAIN;
        }
        ip_addr_t ip;
        IP4_ADDR(&ip, 10, 77, 0, 1);
        tcp_arg(pcb, s);
        tcp_err(pcb, failed);
        if (!network_up(0) || tcp_connect(pcb, &ip, n, established))
            return IO_ERROR;
        s->connecting = true;
        return AGAIN;
    }
    }
    if (!s->connected)
        return INVALID;
    if (f->rax == SOCK_SHUTDOWN) {
        if (s->shutdown)
            return INVALID;
        if (s->eof) {
            detach(pcb);
            if (tcp_close(pcb)) {
                tcp_abort(pcb);
                s->failed = true;
            }
            s->pcb = NULL;
        } else if (tcp_shutdown(pcb, 0, 1))
            return IO_ERROR;
        s->shutdown = true;
        return s->failed ? IO_ERROR : 0;
    }
    if (!n || n > 4096)
        return INVALID;
    if (f->rax == SOCK_RECV) {
        if (!s->length)
            return s->eof ? 0 : AGAIN;
        if (n > s->length)
            n = s->length;
        if (!store_user(s->owner, a, s->bytes, n))
            return BAD_ADDRESS;
        s->length -= n;
        memmove(s->bytes, s->bytes+n, s->length);
        if (pcb)
            tcp_recved(pcb, n);
        return n;
    }
    if (s->shutdown || !network_up(s->interface))
        return IO_ERROR;
    u8 data[4096];
    if (!copy_user(s->owner, data, a, n))
        return BAD_ADDRESS;
    if (n > tcp_sndbuf(pcb))
        n = tcp_sndbuf(pcb);
    if (!n)
        return AGAIN;
    err_t e = tcp_write(pcb, data, n, TCP_WRITE_FLAG_COPY);
    if (e)
        return e == ERR_MEM ? AGAIN : IO_ERROR;
    tcp_output(pcb);
    return n;
}
long socket_call(struct frame *f) {
    struct process *p = current->owner;
    if (f->rax == SOCK_OPEN) {
        struct endpoint *s = reserve(p);
        if (!s)
            return TOO_MANY;
        s->pcb = tcp_new();
        if (!s->pcb) {
            release(s);
            return NO_MEMORY;
        }
        return s->id;
    }
    struct endpoint *s = NULL;
    for (unsigned i = 0; i < COUNT; i++)
        if (sockets[i].owner == p && !sockets[i].listener && sockets[i].id == f->rdi)
            s = &sockets[i];
    if (!s)
        return BAD_FD;
    if (f->rax == SOCK_CLOSE) {
        release(s);
        return 0;
    }
    u64 deadline = ticks + s->timeout;
    for (;;) {
        long rc = operate(s, f);
        if (rc != AGAIN || !s->timeout)
            return rc;
        if (ticks >= deadline)
            return TIMED_OUT;
        sleep_ticks(1);
        if (s->owner != p || s->id != f->rdi)
            return BAD_FD;
    }
}
static void poller(void) {
    for (;;) {
        stack_poll();
        sleep_ticks(1);
    }
}
void sockets_start(void) {
    stack_start();
    KASSERT(thread_start(poller));
}
void socket_test(bool lan) {
    sockets_start();
    long pid = spawn(NULL, 6, network_mac(0)[5] + (lan ? 100 : 0));
    KASSERT(pid > 0);
    int status;
    while (!last_id && !collect(0, pid, &status))
        sleep_ticks(1);
    KASSERT(sockets[0].owner && sockets[0].id == 1);
    long other = spawn(NULL, 6, 99);
    KASSERT(other > 0);
    while (!collect(0, other, &status))
        sleep_ticks(1);
    KASSERT(!status && sockets[0].owner);
    while (!collect(0, pid, &status))
        sleep_ticks(1);
    log_start("NET", "socket probe status=");
    serial_number(status);
    serial_write("\n");
    KASSERT(!status);
    for (unsigned i = 0; i < COUNT; i++)
        KASSERT(!sockets[i].owner);
    log_start("PASS", "Ring 3 sockets and exit cleanup\n");
}
