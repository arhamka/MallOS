#include "tls.h"
#include <string.h>

static struct {
    uint8_t magic[4];
    unsigned id, dn_len, cert_len;
    uint8_t dn[128], point[65], scalar[32], leaf[1024], trusted[STATIONS][32];
} __attribute__((packed)) bundle;
unsigned node_id;
uint8_t pins[STATIONS][32];
static br_x509_trust_anchor ca;
static br_x509_certificate leaf;
static br_ec_private_key key;

bool load_identity(unsigned id) {
    if (id < 1 || id > STATIONS || !rng_start() ||
        call(NODE_CONFIG, (long)&bundle, sizeof(bundle)) != sizeof(bundle) ||
        memcmp(bundle.magic, "MC01", 4) || bundle.id != id ||
        !bundle.dn_len || bundle.dn_len > sizeof(bundle.dn) ||
        !bundle.cert_len || bundle.cert_len > sizeof(bundle.leaf))
        return false;
    node_id = id;
    ca.dn = (br_x500_name){bundle.dn, bundle.dn_len};
    ca.flags = BR_X509_TA_CA;
    ca.pkey.key_type = BR_KEYTYPE_EC;
    ca.pkey.key.ec = (br_ec_public_key){BR_EC_secp256r1, bundle.point, 65};
    key = (br_ec_private_key){BR_EC_secp256r1, bundle.scalar, 32};
    leaf = (br_x509_certificate){bundle.leaf, bundle.cert_len};
    memcpy(pins, bundle.trusted, sizeof(pins));
    return true;
}

// Delegate all chain, signature, name and date checks to BearSSL. Hash
// the original leaf bytes as they arrive and additionally require a pin.
static void begin_chain(const br_x509_class **ctx, const char *name) {
    struct verifier *v = (void *)ctx;
    v->count = v->peer = v->error = 0;
    br_sha256_init(&v->hash);
    v->x509.vtable->start_chain(&v->x509.vtable, name);
}
static void begin_cert(const br_x509_class **ctx, uint32_t len) {
    struct verifier *v = (void *)ctx;
    v->count++;
    v->x509.vtable->start_cert(&v->x509.vtable, len);
}
static void append(const br_x509_class **ctx, const unsigned char *data, size_t n) {
    struct verifier *v = (void *)ctx;
    if (v->count == 1)
        br_sha256_update(&v->hash, data, n);
    v->x509.vtable->append(&v->x509.vtable, data, n);
}
static void end_cert(const br_x509_class **ctx) {
    struct verifier *v = (void *)ctx;
    v->x509.vtable->end_cert(&v->x509.vtable);
}
static unsigned end_chain(const br_x509_class **ctx) {
    struct verifier *v = (void *)ctx;
    v->error = v->x509.vtable->end_chain(&v->x509.vtable);
    if (v->error)
        return v->error;
    br_sha256_out(&v->hash, v->fingerprint);
    unsigned matches = 0;
    for (unsigned i = 0; i < STATIONS; i++)
        if ((node_id == 1 ? i > 0 : i == 0) && !crypto_verify32(pins[i], v->fingerprint)) {
            v->peer = i+1;
            matches++;
        }
    if (matches != 1)
        v->error = BR_ERR_X509_NOT_TRUSTED;
    return v->error;
}
static const br_x509_pkey *public_key(const br_x509_class *const *ctx, unsigned *usages) {
    const struct verifier *v = (const void *)ctx;
    return v->x509.vtable->get_pkey(&v->x509.vtable, usages);
}
static const br_x509_class validator = {
    sizeof(struct verifier), begin_chain, begin_cert, append, end_cert, end_chain, public_key
};
bool tls_start(struct tls *t, long fd) {
    memset(t, 0, sizeof(*t));
    t->fd = fd;
    long epoch = call(WALL_TIME, 0, 0);
    if (fd <= 0 || !node_id || epoch <= 0 || call(SOCK_TIMEOUT, fd, 0))
        return false;
    struct verifier *v = &t->verify;
    v->vtable = &validator;
    if (node_id == 1) {
        br_ssl_server_context *s = &t->side.server;
        br_ssl_server_init_minf2g(s, &leaf, 1, &key);
        br_x509_minimal_init_full(&v->x509, &ca, 1);
        br_ssl_server_set_trust_anchor_names_alt(s, &ca, 1);
        br_ssl_engine_set_default_ecdsa(&s->eng);
        t->engine = &s->eng;
    } else {
        br_ssl_client_context *c = &t->side.client;
        br_ssl_client_init_full(c, &v->x509, &ca, 1);
        br_ssl_client_set_single_ec(c, &leaf, 1, &key, BR_KEYTYPE_SIGN, BR_KEYTYPE_EC,
                                    br_ec_get_default(), br_ecdsa_sign_asn1_get_default());
        t->engine = &c->eng;
    }
    br_x509_minimal_set_time(&v->x509, epoch/86400+719528, epoch%86400);
    br_ssl_engine_context *e = t->engine;
    br_ssl_engine_set_x509(e, &v->vtable);
    br_ssl_engine_set_versions(e, BR_TLS12, BR_TLS12);
    static const uint16_t suites[] = {BR_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256};
    br_ssl_engine_set_suites(e, suites, 1);
    br_ssl_engine_add_flags(e, BR_OPT_NO_RENEGOTIATION);
    br_ssl_engine_set_buffer(e, t->buf, sizeof(t->buf), 1);
    uint8_t entropy[48];
    random_bytes(entropy, sizeof(entropy));
    br_ssl_engine_inject_entropy(e, entropy, sizeof(entropy));
    crypto_wipe(entropy, sizeof(entropy));
    return node_id == 1 ? br_ssl_server_reset(&t->side.server) :
        br_ssl_client_reset(&t->side.client, "core.internal", 0);
}
bool tls_poll(struct tls *t) {
    br_ssl_engine_context *e = t->engine;
    for (int i = 0; i < 16; i++) {
        unsigned state = br_ssl_engine_current_state(e);
        if (state & BR_SSL_CLOSED) {
            t->error = br_ssl_engine_last_error(e);
            return false;
        }
        if (state & (BR_SSL_SENDAPP | BR_SSL_RECVAPP)) {
            if (!t->verify.peer || t->verify.error)
                return false;
            t->ready = true;
        }
        bool send = state & BR_SSL_SENDREC;
        if (!send && !(state & BR_SSL_RECVREC))
            break;
        size_t n;
        uint8_t *buf = send ? br_ssl_engine_sendrec_buf(e,&n) : br_ssl_engine_recvrec_buf(e,&n);
        long rc = call3(send ? SOCK_SEND : SOCK_RECV, t->fd, (long)buf, n > 4096 ? 4096 : n);
        if (rc == AGAIN)
            break;
        if (rc <= 0) {
            t->error = IO_ERROR;
            return false;
        }
        if (send)
            br_ssl_engine_sendrec_ack(e, rc);
        else
            br_ssl_engine_recvrec_ack(e, rc);
    }
    return true;
}
long tls_read(struct tls *t, void *dst, unsigned len) {
    size_t n;
    uint8_t *buf = br_ssl_engine_recvapp_buf(t->engine, &n);
    if (!t->ready || !buf)
        return AGAIN;
    if (n > len)
        n = len;
    memcpy(dst, buf, n);
    br_ssl_engine_recvapp_ack(t->engine, n);
    return n;
}
long tls_write(struct tls *t, const void *src, unsigned len) {
    size_t n;
    uint8_t *buf = br_ssl_engine_sendapp_buf(t->engine, &n);
    if (!t->ready || !buf)
        return AGAIN;
    if (n > len)
        n = len;
    memcpy(buf, src, n);
    br_ssl_engine_sendapp_ack(t->engine, n);
    br_ssl_engine_flush(t->engine, 0);
    return n;
}
void tls_drop(struct tls *t) {
    if (t->fd > 0)
        call(SOCK_CLOSE, t->fd, 0);
    crypto_wipe(t, sizeof(*t));
}
void tls_close(struct tls *t) {
    if (t->engine && t->ready) {
        br_ssl_engine_close(t->engine);
        tls_poll(t);
    }
    tls_drop(t);
}
long listen_core(void) {
    long fd = call(SOCK_OPEN, 0, 0);
    if (fd <= 0)
        return fd;
    if (!call(SOCK_BIND, fd, 8443) && !call(SOCK_LISTEN, fd, 12))
        return fd;
    call(SOCK_CLOSE, fd, 0);
    return IO_ERROR;
}
long connect_core(unsigned timeout) {
    long fd = call(SOCK_OPEN, 0, 0);
    if (fd <= 0)
        return fd;
    if (!call(SOCK_TIMEOUT, fd, timeout) && !call3(SOCK_CONNECT, fd, 1, 8443))
        return fd;
    call(SOCK_CLOSE, fd, 0);
    return IO_ERROR;
}
