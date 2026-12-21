#pragma once
#include "abi.h"
#include "memory.h"
#define THREADS 32
#define STACK 16384
enum state { UNUSED, NEW, READY, RUNNING, BLOCKED, ZOMBIE };
struct thread {
    u64 id;
    struct process *owner;
    u64 user_stack, stack_pages;
    const void *waiting;
    struct rwlock *held[4];
    unsigned depth;
    u64 run, wait, wake, stamp, since;
    u64 boost_start, recent_service;
    unsigned level, slice;
    enum state state;
    struct frame *frame;
    void *stack;
    _Alignas(16) u8 fx[512];
};
extern struct thread threads[THREADS], *current;
extern u64 switches;
struct thread *thread_start(void (*entry)(void));
struct frame *schedule(struct frame *f);
void yield(void);
void thread_test(void);
void scheduler_test(void);
void scheduler_lab(unsigned);
void sleep_ticks(u64 n);
void ready(struct thread *t);
extern u64 preemptions, boosts, demotions;
void reap(void);
#define PROCESSES 16
enum { CAP_OUTPUT = 1, CAP_SPAWN = 2, CAP_INPUT = 4, CAP_FILES = 8, CAP_IPC = 16, CAP_VIDEO = 32, CAP_NET = 64, CAP_LISTEN = 128, CAP_PRIVATE = 256, CAP_SERVER = 512, CAP_TEST = 1024, CAP_DISPLAY_PREFS = 2048 };
struct process {
    struct channel *channel;
    struct file_descriptor {
        struct node *node;
        unsigned pos, flags;
    } fd[FD_LIMIT];
    u64 pid, parent, space, uid, caps;
    const char *role;
    const char *application;
    int status;
    u64 runtime, preempted, brk;
};
extern struct process processes[PROCESSES];
struct process *process_new(struct process *parent, u64 caps);
enum state state_of(struct process *p);
void terminate(struct process *p, int status);
bool collect(u64 parent, u64 pid, int *status);
void process_test(void);
bool copy_user(struct process *p, void *dst, u64 src, size_t len);
void isolation_test(void);
struct thread *user_thread(struct process *p, u64 ip, u64 arg);
void ring_test(void);
struct frame *syscall(struct frame *f);
void syscall_test(void);
long spawn(struct process *parent, u64 program, u64 arg);
void program_test(void);
void diagnostics(void);
void display_core(u64 ticks, u64 switches, u64 pages, u64 calls, u64 faults, u64 queued);
struct thread *idle_thread(void);
bool store_user(struct process *, u64, const void *, size_t);
extern bool probe_mode;
void disconnect(struct process *);
long ipc(struct frame *);
void ipc_check(void);
extern u64 channels, messages, shared_maps;
long video_call(struct frame *);
long socket_call(struct frame *);
void release_sockets(struct process *);
void sockets_start(void);
unsigned socket_count(void);
void socket_test(bool lan);
extern u64 boot_epoch, jitter[16];
long platform_call(struct frame *);
