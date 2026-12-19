#include "runtime.h"

static long wait_for(long child) {
    CHECK(child > 0);
    long status;
    while ((status = call(WAIT,child,0)) == AGAIN) CHECK(!call(SLEEP,2,0));
    return status;
}

void _start(void) {
    unsigned short cs;
    __asm__ volatile("mov %%cs,%0" : "=r"(cs));
    CHECK((cs & 3) == 3);
    PRINT("init entered ring 3");
    CHECK(call(SPAWN,-1,0) == INVALID && call(WAIT,0,0) == INVALID);
    long a = call(SPAWN,1,41), b = call(SPAWN,1,42);
    CHECK(a > 0 && b > a);
    long sleeper = call(SPAWN,2,4);
    CHECK(sleeper > 0 && !call(KILL,sleeper,0) && wait_for(sleeper) == 9);
    for (int i = 0; i < 4; ++i) CHECK(wait_for(call(SPAWN,2,i)) == 142);
    CHECK(wait_for(a) == 41 && wait_for(b) == 42);
    CHECK(call(WAIT,a,0) == INVALID);
    PRINT("init collected children");
    stop(0);
}
