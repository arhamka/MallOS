#include <string.h>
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
struct fixture {
    char name[32], password[64];
    unsigned role, mode;
};
static void login_test(struct fixture *f) {
    struct body b = {.op=LOGIN};
    memcpy(b.name,f->name,sizeof(b.name));
    memcpy(b.secret,f->password,sizeof(b.secret));
    if (f->mode == 1) {
        b.secret[0] = '!';
        for (unsigned i=0; i<3; i++)
            CHECK(exchange(AUTH,b,ERROR_MSG).status == (i<2 ? LOGIN_FAILED : LOCKED));
        memcpy(b.secret,f->password,sizeof(b.secret));
        CHECK(exchange(AUTH,b,ERROR_MSG).status == LOCKED);
        PRINT("lockout verified");
    } else if (f->mode == 2) {
        CHECK(exchange(AUTH,b,ERROR_MSG).status == LOGIN_FAILED);
        PRINT("disabled account rejected");
    } else {
        struct body session = exchange(AUTH,b,RESULT);
        CHECK(session.value == f->role);
        struct body q = {.op=GET_STATUS,.value=1};
        CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
        memcpy(q.session,session.session,32);
        CHECK(exchange(QUERY,q,RESPONSE).value == f->role);
        q.op = LOGOUT;
        CHECK(exchange(COMMAND,q,RESULT).op == LOGOUT);
        CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
        PRINT("session login logout verified");
        crypto_wipe(&q,sizeof(q));
        crypto_wipe(&session,sizeof(session));
    }
    crypto_wipe(&b,sizeof(b));
    crypto_wipe(f,sizeof(*f));
}

void application(long id) {
    CHECK(load_identity(id) && tls_start(&w.tls, connect_core(4000)));
    CHECK(exchange(HELLO, (struct body){.target=1}, ERROR_MSG).status == UNENROLLED);
    CHECK(exchange(HELLO, (struct body){.target=id}, ACK).target == id);
    CHECK(exchange(QUERY, (struct body){.op=GET_STATUS}, ERROR_MSG).status == NO_AUTH);
    PRINT("Core identity verified");
    struct fixture f;
    long n = call(TEST_INPUT,(long)&f,sizeof(f));
    if (n != MISSING) {
        CHECK(n == sizeof(f));
        login_test(&f);
        drop(&w);
        return;
    }
    for (int i=0; i<6; i++) {
        CHECK(exchange(HEARTBEAT, (struct body){0}, HEARTBEAT).timestamp > 0);
        if (id == 2 && i == 2)
            break;
        delay(250);
    }
    PRINT("Core heartbeat verified");
    drop(&w);
}
