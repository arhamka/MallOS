#include "secure.h"

static uint64_t work[508*128];
static void decode(uint8_t *dst, const char *hex) {
    for (unsigned i = 0; hex[i]; i++) {
        unsigned v = hex[i] < 'a' ? hex[i]-'0' : hex[i]-'a'+10;
        if (!(i%2))
            *dst = v << 4;
        else
            *dst++ |= v;
    }
}
void application(long arg) {
    (void)arg;
    uint8_t a[32], b[32], pass[16], salt[16];
    digest("abc", 3, a);
    decode(b, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(!crypto_verify32(a, b));
    decode(pass, "d19cfb8cb3940aba546f0be57895e2cc");
    decode(salt, "869fe55aab069c5abcf9e7ba6444a846");
    decode(b, "ff76f317ce99c1b00e342ae5b630ef8815ff43c436dd27602024377ff5cf1712");
    crypto_argon2(a, 32, work, (crypto_argon2_config){CRYPTO_ARGON2_ID,508,3,1},
                  (crypto_argon2_inputs){pass,salt,16,16}, crypto_argon2_no_extras);
    CHECK(!crypto_verify32(a, b));
    PRINT("SHA256 and Argon2id known answers verified");
    CHECK(call(WALL_TIME, 0, 0) > 0);
    CHECK(call(SEED, 0, 1) == INVALID);
    CHECK(call(SEED, 0, 208) == BAD_ADDRESS);
    CHECK(rng_start() && call(SEED, 0, 208) == IO_ERROR);
    random_bytes(a, 32);
    random_bytes(b, 32);
    CHECK(crypto_verify32(a,b));
    crypto_wipe(a, sizeof(a));
    for (unsigned i = 0; i < sizeof(a); i++)
        CHECK(!a[i]);
    PRINT("DRBG, wipe and UTC verified");
}
