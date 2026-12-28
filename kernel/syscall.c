#include "vfs.h"
#include "device.h"
#include "task.h"
#include "abi.h"
#include "net.h"

typedef long handler(struct frame *);
static long runtime_stats(struct frame *f) {
    struct runtime_stats r = {
        network_card(0)->reads,network_card(0)->writes,network_card(0)->errors,free_pages,heap_used,switches,ticks/HZ,
        {network_mac(0)[0],network_mac(0)[1],network_mac(0)[2],network_mac(0)[3],network_mac(0)[4],network_mac(0)[5]},network_card(0)->status == ONLINE && network_up(0),network_mac(0)[5],network_up(1),0,0,0,{0}
    };
    for (unsigned i=0;i<PROCESSES;i++) r.processes+=!!processes[i].pid;
    for (unsigned i=0;i<THREADS;i++) {
        r.threads+=threads[i].state!=UNUSED;
        if (threads[i].state==READY && threads+i!=idle_thread()) {
            r.ready++;
            r.queue[threads[i].level]++;
        }
    }
    return store_user(current->owner, f->rdi, &r, sizeof(r)) ? 0 : BAD_ADDRESS;
}
static long pid(struct frame *f) {
    (void)f;
    return current->owner->pid;
}
static long tid(struct frame *f) {
    (void)f;
    return current->id;
}
static long clock_read(struct frame *f) {
    (void)f;
    return ticks;
}
static long relinquish(struct frame *f) {
    (void)f;
    return 0;
}

static long output(struct frame *f) {
    char text[257];
    if (!f->rsi || f->rsi >= sizeof(text))
        return INVALID;
    if (!copy_user(current->owner, text, f->rdi, f->rsi))
        return BAD_ADDRESS;
    for (u64 i = 0; i < f->rsi; ++i)
        if (text[i] < 32 || text[i] > 126)
            return INVALID;
    text[f->rsi] = 0;
    log_start("USER", "pid=");
    serial_number(current->owner->pid);
    serial_write(" ");
    serial_write(text);
    serial_write("\n");
    return f->rsi;
}

static long sleep(struct frame *f) {
    if (!f->rdi || f->rdi > 60 * HZ)
        return INVALID;
    current->wake = ticks + f->rdi;
    current->state = BLOCKED;
    return 0;
}

static long exit_group(struct frame *f) {
    if (f->rdi > 127)
        return INVALID;
    terminate(current->owner, f->rdi);
    return 0;
}

static long grow(struct frame *f) {
    struct process *p = current->owner;
    if (f->rdi != PAGE)
        return INVALID;
    if (p->brk >= ((p->caps & CAP_SERVER) ? 0x12000000 : (p->caps & CAP_VIDEO) ? 0x11000000 : 0x10100000) ||
        !page_new(p->space, p->brk, USER | WRITE))
        return NO_MEMORY;
    p->brk += PAGE;
    return p->brk - PAGE;
}

static long create(struct frame *f) {
    struct process *p = current->owner;
    if (!translate(p->space, f->rdi, USER | EXEC))
        return BAD_ADDRESS;
    struct thread *t = user_thread(p, f->rdi, f->rsi);
    return t ? (long)t->id : AGAIN;
}

static long exit_thread(struct frame *f) {
    (void)f;
    current->state = ZOMBIE;
    if (state_of(current->owner) == NEW)
        terminate(current->owner, 0);
    return 0;
}

static long launch(struct frame *f) {
    return spawn(current->owner, f->rdi, f->rsi);
}

static long child_control(struct frame *f) {
    for (struct process *p = processes; p < processes + PROCESSES; ++p) {
        if (p->pid != f->rdi || p->parent != current->owner->pid)
            continue;
        if (f->rax == KILL) {
            if (state_of(p) == ZOMBIE)
                return INVALID;
            terminate(p, 9);
            return 0;
        }
        int status;
        return collect(current->owner->pid, p->pid, &status) ? status : AGAIN;
    }
    return INVALID;
}

static const struct {
    handler *fn;
    u64 cap;
} calls[] = {[CONNECT] = {ipc, CAP_IPC},
             [SEND] = {ipc, CAP_IPC},
             [RECEIVE] = {ipc, CAP_IPC},
             [PIPE_PUSH] = {ipc, CAP_IPC},
             [PIPE_PULL] = {ipc, CAP_IPC},
             [SHARE] = {ipc, CAP_IPC},
             [SIGNAL] = {ipc, CAP_IPC},
             [OBSERVE] = {ipc, CAP_IPC},
             [SEED] = {platform_call, CAP_PRIVATE},
             [WALL_TIME] = {platform_call, CAP_PRIVATE},
             [TEST_INPUT] = {platform_call, CAP_TEST},
             [RUNTIME_STATS] = {runtime_stats, CAP_SERVER},
             [DEVICE_KEY] = {platform_call, CAP_SERVER},
             [MALL_CONFIG] = {platform_call, CAP_SERVER},
             [BOOTSTRAP] = {platform_call, CAP_SERVER},
             [NODE_CONFIG] = {platform_call, CAP_PRIVATE},
             [SOCK_OPEN] = {socket_call, CAP_NET},
             [SOCK_BIND] = {socket_call, CAP_NET | CAP_LISTEN},
             [SOCK_LISTEN] = {socket_call, CAP_NET | CAP_LISTEN},
             [SOCK_ACCEPT] = {socket_call, CAP_NET | CAP_LISTEN},
             [SOCK_CONNECT] = {socket_call, CAP_NET},
             [SOCK_SEND] = {socket_call, CAP_NET},
             [SOCK_RECV] = {socket_call, CAP_NET},
             [SOCK_SHUTDOWN] = {socket_call, CAP_NET},
             [SOCK_CLOSE] = {socket_call, CAP_NET},
             [SOCK_TIMEOUT] = {socket_call, CAP_NET},
             [DISPLAY_PROFILE] = {platform_call, CAP_VIDEO},
             [SCREEN] = {video_call, CAP_VIDEO},
             [PRESENT] = {video_call, CAP_VIDEO},
             [INPUT] = {input, CAP_INPUT},
             [CAPACITY] = {capacity, 0},
             [SEEK_FILE] = {file_call, 0},
             [OPEN] = {file_call, 0},
             [READ] = {file_call, 0},
             [SAVE] = {file_call, 0},
             [STAT] = {file_call, 0},
             [CLOSE] = {file_call, 0},
             [LIST] = {file_call, 0},
             [UNLINK] = {file_call, CAP_FILES},
             [PID] = {pid, 0},
             [TID] = {tid, 0},
             [OUTPUT] = {output, CAP_OUTPUT},
             [YIELD] = {relinquish, 0},
             [SLEEP] = {sleep, 0},
             [EXIT] = {exit_group, 0},
             [GROW] = {grow, 0},
             [THREAD] = {create, 0},
             [THREAD_EXIT] = {exit_thread, 0},
             [CLOCK] = {clock_read, 0},
             [SPAWN] = {launch, CAP_SPAWN},
             [WAIT] = {child_control, 0},
             [KILL] = {child_control, CAP_SPAWN}};

struct frame *syscall(struct frame *f) {
    KASSERT(f->cs == 0x23 && current->owner && root() == current->owner->space);
    KASSERT((u64)f + sizeof(*f) == (u64)current->stack + STACK);
    u64 n = f->rax;
    if (n >= sizeof(calls) / sizeof(calls[0]))
        f->rax = UNKNOWN;
    else if (calls[n].cap & ~current->owner->caps) {
        log_start("DENY", "pid=");
        serial_number(current->owner->pid);
        serial_write(" syscall=");
        serial_number(n);
        serial_write("\n");
        f->rax = DENIED;
    } else
        f->rax = calls[n].fn(f);
    return n == YIELD || current->state != RUNNING ? schedule(f) : f;
}

extern const u8 abi_probe[], abi_end[];
void syscall_test(void) {
    u64 before = free_pages;
    struct process *p = process_new(NULL, 0);
    u64 ip = 0x400000;
    KASSERT(p && page_new(p->space, ip, USER | EXEC));
    size_t n = (u64)abi_end - (u64)abi_probe;
    KASSERT(n <= PAGE);
    memcpy((void *)(hhdm + translate(p->space, ip, USER)), abi_probe, n);
    KASSERT(user_thread(p, ip, p->pid));
    while (state_of(p) != ZOMBIE)
        sleep_ticks(1);
    int status;
    KASSERT(collect(0, p->pid, &status) && !status && before == free_pages);
    log_start("PASS", "Syscall return validation and denial\n");
}
