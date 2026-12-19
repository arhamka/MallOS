#include "secure.h"
#include <string.h>
static br_hmac_drbg_context rng;
static bool initialized;
bool rng_start(void) {
    uint8_t seed[208];
    if (initialized || call(SEED, (long)seed, sizeof(seed)) != sizeof(seed))
        return false;
    br_hmac_drbg_init(&rng, &br_sha256_vtable, seed, sizeof(seed));
    crypto_wipe(seed, sizeof(seed));
    initialized = true;
    return true;
}
void random_bytes(void *dst, size_t len) {
    CHECK(initialized);
    br_hmac_drbg_generate(&rng, dst, len);
}
void digest(const void *data, size_t len, void *out) {
    br_sha256_context h;
    br_sha256_init(&h);
    br_sha256_update(&h, data, len);
    br_sha256_out(&h, out);
    crypto_wipe(&h, sizeof(h));
}
int memcmp(const void *x, const void *y, size_t n) {
    const uint8_t *a = x, *b = y;
    for (size_t i=0; i<n; i++)
        if (a[i] != b[i])
            return a[i]-b[i];
    return 0;
}
void *memmove(void *dst, const void *src, size_t n) {
    if ((uintptr_t)dst <= (uintptr_t)src)
        return memcpy(dst, src, n);
    while (n) {
        n--;
        ((uint8_t *)dst)[n] = ((const uint8_t *)src)[n];
    }
    return dst;
}
