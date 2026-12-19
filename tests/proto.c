#include "proto.h"
#include <string.h>
#ifndef GUEST
#include <assert.h>
#include <stdlib.h>
#define CHECK assert
#else
#include "runtime.h"
#endif

void codec_test(void) {
    struct message m = {0};
    for (unsigned t=HELLO; t<=ERROR_MSG; t++) {
        CHECK(encode(&m,t,1,1));
        unsigned wire = sizeof(m.h)+m.h.length;
        for (unsigned split=0; split<wire; split++) {
            struct decoder d = {0};
            unsigned n = split;
            CHECK(decode(&d,(void *)&m,&n)==0 && n == split);
            n = wire-split;
            CHECK(decode(&d,(uint8_t *)&m+split,&n)==1 && d.m.h.type==t);
            n = wire;
            CHECK(decode(&d,(void *)&m,&n)==-REPEATED);
        }
    }
    for (unsigned i=0; i<7; i++) {
        struct decoder d = {0};
        CHECK(encode(&m,AUTH,1,1));
        switch(i) {
        case 0: m.h.version++; break;
        case 1: m.h.type = 99; break;
        case 2: m.h.length = UINT32_MAX; break;
        case 3: m.h.length = 0; break;
        case 4: m.h.length--; break;
        case 5: m.h.correlation = 0; break;
        case 6: memset(m.b.secret, 'X', sizeof(m.b.secret)); break;
        }
        unsigned n = sizeof(m);
        CHECK(decode(&d,(void *)&m,&n)==-BAD_FRAME);
    }
    CHECK(allowed(HELLO,false,false)==SUCCESS && allowed(HELLO,true,false)==BAD_STATE);
    CHECK(allowed(AUTH,false,false)==BAD_STATE && allowed(AUTH,true,true)==BAD_STATE);
    CHECK(allowed(QUERY,true,false)==NO_AUTH && allowed(COMMAND,true,false)==NO_AUTH);
    CHECK(allowed(EVENT,true,true)==BAD_STATE);
}
#ifndef GUEST
int main(void) {
    codec_test();
    for (unsigned i=0; i<50000; ++i) {
        struct decoder d = {0};
        struct message m = {0};
        encode(&m,1+i%13,1,1);
        uint8_t *p = (void *)&m;
        for (int j=0; j<12; ++j)
            p[rand()%sizeof(m)] = rand();
        unsigned n = rand()%(sizeof(m)+1);
        decode(&d,p,&n);
    }
    return 0;
}
#endif
