#include "wire.h"
#include <string.h>

bool enqueue(struct wire *w, unsigned type, uint64_t correlation, struct body body) {
    struct message m = {.b = body};
    if (!encode(&m, type, w->sequence+1, correlation))
        return false;
    unsigned n = sizeof(m.h)+m.h.length;
    if (n > sizeof(w->output)-w->queued)
        return false;
    memcpy(w->output+w->queued, &m, n);
    crypto_wipe(&m, sizeof(m));
    crypto_wipe(&body, sizeof(body));
    w->queued += n;
    w->sequence++;
    return true;
}
bool pump(struct wire *w) {
    if (w->first != w->end && !w->queued)
        return true;
    if (!tls_poll(&w->tls))
        return false;
    if (w->queued) {
        long n = tls_write(&w->tls, w->output, w->queued);
        if (n > 0) {
            w->queued -= n;
            memmove(w->output, w->output+n, w->queued);
            crypto_wipe(w->output+w->queued, n);
            return tls_poll(&w->tls);
        }
    }
    return true;
}
int receive(struct wire *w) {
    if (w->first == w->end) {
        long n = tls_read(&w->tls, w->input, sizeof(w->input));
        if (n == AGAIN)
            return 0;
        if (n <= 0)
            return -BAD_FRAME;
        w->first = 0;
        w->end = n;
    }
    unsigned n = w->end-w->first;
    int rc = decode(&w->decoder, w->input+w->first, &n);
    crypto_wipe(w->input+w->first, n);
    w->first += n;
    return rc;
}
void drop(struct wire *w) {
    tls_close(&w->tls);
    crypto_wipe(w, sizeof(*w));
}
