#include "wire.h"
#include "auth.h"
#include <string.h>

#define CLIENTS 12
struct client {
    struct wire wire;
    struct session session;
    long last;
    unsigned node;
    uint64_t request;
};
static struct client peers[CLIENTS];

static long utc(void) { return call(WALL_TIME, 0, 0); }
static bool reply(struct client *c, unsigned type, struct body b) {
    return enqueue(&c->wire, type, c->request, b);
}
static bool reject(struct client *c, unsigned error) {
    return reply(c, ERROR_MSG, (struct body){.status=error});
}
static bool handle(struct client *c, struct message *m) {
    struct body *b = &m->b;
    if (m->h.correlation <= c->request)
        return false;
    c->request = m->h.correlation;
    struct session *s = &c->session;
    int error = allowed(m->h.type, c->node != 0, s->user != 0);
    if (!error && m->h.type != HELLO && m->h.type != AUTH &&
        (m->h.type != HEARTBEAT || s->user))
        error = authorize(s,b);
    if (error)
        return reject(c, error);
    switch (m->h.type) {
    case HELLO:
        if (b->target != c->wire.tls.verify.peer)
            return reject(c, UNENROLLED);
        for (unsigned i = 0; i < CLIENTS; i++)
            if (peers[i].node == b->target)
                return reject(c, CONFLICT);
        if (!commit(&(struct record){.action=ONLINE_EVENT,.station=b->target}))
            return false;
        c->node = b->target;
        print("Core online node=%u", c->node);
        return reply(c, ACK, (struct body){.target=c->node,.timestamp=utc()});
    case AUTH: {
        if (b->op != LOGIN)
            return reject(c,UNSUPPORTED);
        int rc = authenticate(s,c->node,b);
        c->last = now();
        if (rc)
            return reject(c,rc);
        struct body result = {.op=LOGIN,.target=users[s->user].shop,.value=users[s->user].role,
                              .timestamp=utc(),.after=sequence};
        memcpy(result.session,s->token,32);
        return reply(c,RESULT,result);
    }
    case COMMAND:
        if (b->op == LOGOUT) {
            bool ok = invalidate(s,c->node,SIGNED_OUT);
            return ok ? reply(c,RESULT,(struct body){.op=LOGOUT}) : reject(c,UNAVAILABLE);
        }
        return reject(c,UNSUPPORTED);
    case QUERY:
        if (b->op != GET_STATUS)
            return reject(c,UNSUPPORTED);
        s->active = now();
        return reply(c,RESPONSE,(struct body){.op=GET_STATUS,.target=users[s->user].shop,
                     .value=users[s->user].role,.timestamp=utc(),.after=sequence});
    case HEARTBEAT:
        c->last = now();
        return reply(c, HEARTBEAT, (struct body){.timestamp=utc()});
    default:
        return reject(c, UNSUPPORTED);
    }
}
static void disconnect(struct client *c) {
    if (c->node) {
        if (!commit(&(struct record){.action=OFFLINE_EVENT,.station=c->node}))
            PRINT("MallDB unavailable");
        print("Core offline node=%u", c->node);
    }
    invalidate(&c->session,c->node,LOST);
    drop(&c->wire);
    crypto_wipe(c, sizeof(*c));
}
static bool step(struct client *c) {
    if (now()-c->last > 6000 || !pump(&c->wire))
        return false;
    if (expired(&c->session)) {
        if (!invalidate(&c->session,c->node,TIMED_OUT_EVENT) ||
            !enqueue(&c->wire,EVENT,0,(struct body){.op=SESSION_END,.status=EXPIRED}))
            return false;
    }
    for (unsigned i = 0; i < 4; i++) {
        int n = receive(&c->wire);
        if (n <= 0)
            return n == 0;
        struct message *m = &c->wire.decoder.m;
        bool ok = handle(c, m);
        crypto_wipe(m, sizeof(*m));
        if (!ok)
            return false;
    }
    return true;
}
void application(long id) {
    CHECK(id == 1 && load_identity(id));
    if (!database()) {
        PRINT("MallDB rejected, listener disabled");
        for (;;)
            delay(500);
    }
    CHECK(auth_init());
    long listener = listen_core();
    CHECK(listener > 0);
    PRINT("Core listening 10.77.0.1 port 8443");
    unsigned high = 0;
    for (;;) {
        long fd = call(SOCK_ACCEPT, listener, 0);
        unsigned active = 0;
        for (unsigned i=0; i<CLIENTS; i++) {
            struct client *c = peers+i;
            if (!c->wire.tls.fd && fd > 0) {
                c->last = now();
                if (!tls_start(&c->wire.tls, fd))
                    disconnect(c);
                fd = 0;
            }
            if (c->wire.tls.fd && !step(c))
                disconnect(c);
            active += !!c->node;
        }
        if (fd > 0)
            call(SOCK_CLOSE, fd, 0);
        if (active > high) {
            high = active;
            print("Core concurrent=%u", high);
        }
        delay(1);
    }
}
