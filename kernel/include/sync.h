#pragma once
#include "task.h"
struct spinlock {
    unsigned word;
};
struct semaphore {
    unsigned count;
};
struct condition {
    unsigned waiters;
};
struct rwlock {
    u32 readers;
    struct thread *writer;
    unsigned rank;
};
typedef struct rwlock mutex;
extern u64 blocks, acquires, violations;
u64 spin_lock(struct spinlock *);
void spin_unlock(struct spinlock *, u64);
void park(const void *);
void broadcast(const void *);
bool lock(struct rwlock *, bool exclusive);
bool unlock(struct rwlock *);
void wait_condition(struct condition *, mutex *);
void signal_condition(struct condition *);
void down(struct semaphore *);
void up(struct semaphore *);
void sync_test(void);
