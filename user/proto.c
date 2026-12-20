#include "proto.h"
#include <string.h>

// Lengths are exact prefixes of the v1 payload. No optional trailing bytes.
unsigned payload_size(unsigned type) {
    switch (type) {
    case HELLO: return 16;
    case AUTH: return 160;
    case HEARTBEAT: case SUBSCRIBE: case SYNC_REQ: case QUERY: return 64;
    case COMMAND: return 160;
    case RESULT: case ACK: case ERROR_MSG: return 64;
    case EVENT: case SYNC_RESP: case RESPONSE: case DATA_PAGE: return 256;
    default: return 0;
    }
}
bool encode(struct message *m, unsigned type, uint64_t sequence, uint64_t correlation) {
    unsigned size = payload_size(type);
    if (!size || !sequence || (!correlation && type != EVENT))
        return false;
    m->h = (struct header){size,1,type,sequence,correlation};
    return true;
}
static bool canonical(const char *s, unsigned n) {
    unsigned i = 0;
    for (; i < n && s[i]; i++)
        if (s[i] < 32 || s[i] > 126)
            return false;
    if (i == n)
        return false;
    for (; i < n; i++)
        if (s[i])
            return false;
    return true;
}
// Caller consumes a complete message before the next call. A negative
// result is terminal for this stream, including malformed lengths.
int decode(struct decoder *d, const uint8_t *src, unsigned *len) {
    struct header *h = &d->m.h;
    unsigned used = 0;
    while (used < *len) {
        unsigned total = sizeof(*h);
        if (d->have >= total)
            total += h->length;
        unsigned n = total - d->have;
        if (n > *len-used)
            n = *len-used;
        memcpy((uint8_t *)&d->m + d->have, src+used, n);
        used += n;
        d->have += n;
        if (d->have < sizeof(*h))
            continue;
        if (h->version != 1 || !h->length || h->length != payload_size(h->type) ||
            (!h->correlation && h->type != EVENT))
            return -BAD_FRAME;
        if (h->sequence <= d->sequence || h->sequence != d->sequence+1)
            return -REPEATED;
        if (d->have == sizeof(*h) + h->length) {
            struct body *b = &d->m.b;
            memset((uint8_t *)b+h->length, 0, sizeof(*b)-h->length);
            if (h->type!=DATA_PAGE && (!canonical(b->name, sizeof(b->name)) ||
                !canonical(b->secret, sizeof(b->secret)) ||
                !canonical(b->detail, sizeof(b->detail))))
                return -BAD_FRAME;
            d->sequence = h->sequence;
            d->have = 0;
            *len = used;
            return 1;
        }
    }
    return 0;
}
int allowed(unsigned type, bool identified, bool logged_in) {
    if (type == HELLO)
        return identified ? BAD_STATE : SUCCESS;
    if (!identified)
        return BAD_STATE;
    switch (type) {
    case AUTH: return logged_in ? BAD_STATE : SUCCESS;
    case HEARTBEAT: return SUCCESS;
    case SUBSCRIBE: case SYNC_REQ: case COMMAND: case QUERY:
        return logged_in ? SUCCESS : NO_AUTH;
    default: return BAD_STATE;
    }
}
