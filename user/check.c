#include "wire.h"
static struct wire w;
static uint64_t request;
static struct body exchange(unsigned type, struct body b, unsigned expect) {
    CHECK(enqueue(&w, type, ++request, b));
    long deadline = now()+6000;
    while (now() < deadline) {
        CHECK(pump(&w));
        int n = receive(&w);
        CHECK(n >= 0);
        if (n) {
            struct message *m = &w.decoder.m;
            CHECK(m->h.correlation == request && m->h.type == expect);
            return m->b;
        }
        delay(1);
    }
    stop(1);
}
void application(long id) {
    CHECK(load_identity(id) && tls_start(&w.tls, connect_core(4000)));
    CHECK(exchange(HELLO, (struct body){.target=1}, ERROR_MSG).status == UNENROLLED);
    CHECK(exchange(HELLO, (struct body){.target=id}, ACK).target == id);
    CHECK(exchange(QUERY, (struct body){.op=GET_STATUS}, ERROR_MSG).status == NO_AUTH);
    PRINT("Core identity verified");
    for (int i=0; i<6; i++) {
        CHECK(exchange(HEARTBEAT, (struct body){0}, HEARTBEAT).timestamp > 0);
        if (id == 2 && i == 2)
            break;
        delay(250);
    }
    PRINT("Core heartbeat verified");
    drop(&w);
}
