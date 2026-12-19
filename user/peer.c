#include "runtime.h"
void application(long name) {
    CHECK(call(SHARE, 0, 0) == DENIED);
    CHECK(!call(CONNECT, name, 0));
    volatile unsigned *shared = (void *)call(SHARE, 0, 0);
    CHECK((long)shared > 0 && shared[0] == 777);
    shared[1] = 999;
    char buf[8];
    CHECK(call(PIPE_PULL, (long)buf, 2) == 2 && buf[0] == 'a' && buf[1] == 'b');
    CHECK(call(PIPE_PULL, (long)buf, 8) == 1 && buf[0] == 'c');
    unsigned v;
    CHECK(call(RECEIVE, (long)&v, 1) == FULL);
    for (unsigned i = 0; i < 1024; i++)
        CHECK(call(RECEIVE, (long)&v, 4) == 4 && v == i);
    CHECK(!call(SIGNAL, 1, 0));
    CHECK(!delay(4));
}
