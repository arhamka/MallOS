#include "wire.h"
#include <string.h>

static struct wire w;
#define t w.tls
void codec_test(void);
static void protocol(long id) {
    codec_test();
    long deadline = now() + 4000;
    if (id == 2) {
        CHECK(enqueue(&w, HELLO, 1, (struct body){.target=2}));
        CHECK(enqueue(&w, QUERY, 2, (struct body){.op=GET_STATUS}));
        // Split the first header over TLS records. Coalesce its remainder
        // with the second request in a single record.
        CHECK(tls_write(&t, w.output, 3) == 3);
        w.queued -= 3;
        memmove(w.output,w.output+3,w.queued);
    }
    unsigned count = 0;
    while (now() < deadline) {
        CHECK(pump(&w));
        int rc = receive(&w);
        CHECK(rc >= 0);
        if (!rc) {
            delay(1);
            continue;
        }
        struct message *m = &w.decoder.m;
        CHECK(m->h.correlation == ++count);
        if (id == 1) {
            int result = allowed(m->h.type, count > 1, false);
            CHECK(count == 1 ? m->h.type == HELLO && result == SUCCESS :
                              m->h.type == QUERY && result == NO_AUTH);
            CHECK(enqueue(&w, result ? ERROR_MSG : ACK, count, (struct body){.status=result}));
        } else {
            CHECK(count == 1 ? m->h.type == ACK : m->h.type == ERROR_MSG && m->b.status == NO_AUTH);
        }
        if (count == 2) {
            if (id == 1)
                CHECK(pump(&w));
            else {
                while (now() < deadline && pump(&w))
                    delay(1);
                CHECK(br_ssl_engine_current_state(t.engine) == BR_SSL_CLOSED && !t.error);
            }
            CHECK(!w.queued);
            PRINT("MallProto verified");
            return;
        }
    }
    stop(1);
}
static const char sample[] = "MallOS confidential payload";
void application(long id) {
    CHECK(load_identity(id));
    long fd;
    if (id == 1) {
        long listener = listen_core();
        CHECK(listener > 0 && !call(SOCK_TIMEOUT, listener, 15000));
        PRINT("TLS listening");
        fd = call(SOCK_ACCEPT, listener, 0);
    } else
        fd = connect_core(4000);
    CHECK(tls_start(&t, fd));
    long deadline = now()+8000;
    bool sent = false;
    while (now() < deadline) {
        if (!tls_poll(&t)) {
            print("TLS rejected engine=%u validator=%u", (unsigned)t.error, t.verify.error);
            tls_drop(&t);
            return;
        }
        if (id != 1 && !sent && tls_write(&t, sample, sizeof(sample)) == sizeof(sample))
            sent = true;
        char data[sizeof(sample)];
        if (tls_read(&t, data, sizeof(data)) == sizeof(data)) {
            CHECK(!memcmp(data, sample, sizeof(data)) && t.verify.peer == 3-id);
            if (id == 1)
                CHECK(tls_write(&t, data, sizeof(data)) == sizeof(data) && tls_poll(&t));
            protocol(id);
            PRINT("TLS authenticated echo");
            tls_close(&t);
            return;
        }
        delay(1);
    }
    PRINT("TLS timeout");
    stop(1);
}
