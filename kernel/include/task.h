#pragma once
#include "memory.h"
#define THREADS 32
#define STACK 16384
enum state { UNUSED, NEW, READY, RUNNING, BLOCKED, ZOMBIE };
struct thread {
    u64 id;
    u64 run, wait, wake, stamp, since;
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
void sleep_ticks(u64 n);
void ready(struct thread *t);
extern u64 preemptions, boosts, demotions;
