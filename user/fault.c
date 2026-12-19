#include "runtime.h"

void application(long which) {
    switch (which) {
    case 0: // Other processes' heap VA
        *(volatile long *)0x10000000 = 1;
        break;
    case 1:
        (void)*(volatile long *)0xffffffff80000000UL;
        break;
    case 2:
        *(volatile char *)0x400000 = 1;
        break;
    case 3: {
        long page = call(GROW, 4096, 0);
        CHECK(page > 0);
        *(volatile unsigned char *)page = 0xc3;
        ((void (*)(void))page)();
        break;
    }
    default:
        for (;;)
            call(SLEEP, 100, 0);
    }
    stop(1);
}
