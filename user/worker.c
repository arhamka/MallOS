#include "runtime.h"

static volatile long shared, child_id;
static void peer(long arg) {
    CHECK(arg == call(PID, 0, 0));
    child_id = call(TID, 0, 0);
    shared = arg;
    call(THREAD_EXIT, 0, 0);
    __builtin_trap();
}

void application(long status) {
    long pid = call(PID, 0, 0), tid = call(TID, 0, 0);
    CHECK(pid > 0 && tid > 0 && !shared);
    CHECK(call(CLOSE, 0, 0) == BAD_FD);
    CHECK(call(SEED, 0, 0) == DENIED && call(NODE_CONFIG, 0, 0) == DENIED);
    CHECK(call(SOCK_OPEN, 0, 0) == DENIED);
    CHECK(call(OPEN, (long)"/data/state", F_WRITE) == DENIED);
    CHECK(open_file("/data/display",F_WRITE|F_CREATE)==DENIED);
    CHECK(call(INPUT, 0, 0) == DENIED);
    CHECK(call(SCREEN, 0, 0) == DENIED);
    CHECK(call(SHARE, 0, 0) == DENIED);
    CHECK(call(OUTPUT, 0, 1) == BAD_ADDRESS && call(OUTPUT, -1, 2) == BAD_ADDRESS);
    CHECK(call(OUTPUT, 0xffffffff80000000UL, 1) == BAD_ADDRESS);
    CHECK(call(OUTPUT, 0, 257) == INVALID && call(THREAD, 0, 0) == BAD_ADDRESS);
    CHECK(call(SPAWN, 1, 0) == DENIED && call(GROW, 4095, 0) == INVALID);
    volatile long *data = (void *)call(GROW, 4096, 0);
    CHECK((long)data == 0x10000000 && !*data);
    *data = pid;
    CHECK(call(OUTPUT, (long)data + 4095, 2) == BAD_ADDRESS);
    long child = call(THREAD, (long)peer, pid);
    CHECK(child > 0 && child != tid);
    // This thread cannot observe its peer's store without timer preemption.
    while (!shared)
        __asm__ volatile("pause");
    CHECK(shared == pid && child == child_id);
    long start = call(CLOCK, 0, 0);
    while (call(CLOCK, 0, 0) - start < 64) {
        for (int i = 0; i < 5000; ++i)
            __asm__ volatile("pause");
        CHECK(*data == pid && shared == pid);
    }
    CHECK(!call(YIELD, 0, 0));
    start = call(CLOCK, 0, 0);
    CHECK(!call(SLEEP, 5, 0) && call(CLOCK, 0, 0) - start >= 5);
    CHECK(*data == pid && call(TID, 0, 0) == tid);
    for (int i = 1; i < 256; ++i)
        CHECK(call(GROW, 4096, 0) == 0x10000000 + i * 4096);
    CHECK(call(GROW, 4096, 0) == NO_MEMORY);
    PRINT("worker isolated and preempted");
    stop(status);
}
