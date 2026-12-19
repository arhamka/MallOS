#pragma once
#include "secure.h"
#define STATIONS 32

struct verifier {
    const br_x509_class *vtable;
    br_x509_minimal_context x509;
    br_sha256_context hash;
    unsigned count, peer, error;
    uint8_t fingerprint[32];
};
struct tls {
    union { br_ssl_server_context server; br_ssl_client_context client; } side;
    br_ssl_engine_context *engine;
    struct verifier verify;
    uint8_t buf[BR_SSL_BUFSIZE_BIDI];
    long fd;
    int error;
    bool ready;
};

extern unsigned node_id;
extern uint8_t pins[STATIONS][32];
bool load_identity(unsigned id);
bool tls_start(struct tls *t, long fd);
bool tls_poll(struct tls *t);
long tls_read(struct tls *t, void *dst, unsigned len);
long tls_write(struct tls *t, const void *src, unsigned len);
void tls_drop(struct tls *t);
void tls_close(struct tls *t);
long listen_core(void);
long connect_core(unsigned timeout);
