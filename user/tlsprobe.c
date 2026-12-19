#include "tls.h"
#include <string.h>

static struct tls t;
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
            PRINT("TLS authenticated echo");
            tls_close(&t);
            return;
        }
        delay(1);
    }
    PRINT("TLS timeout");
    stop(1);
}
