#include "auth.h"
#include <string.h>
#define MEMORY_KIB 19456
static void *work;
static uint8_t dummy[16];
bool auth_init(void) {
    for (unsigned i=0; i<MEMORY_KIB/4; i++) {
        long page = call(GROW,4096,0);
        if (page < 0)
            return false;
        if (!i)
            work = (void *)page;
        else if (page != (long)work+4096*i)
            return false;
    }
    random_bytes(dummy, sizeof(dummy));
    return true;
}
static bool verify(const struct account *a, const char *password) {
    uint8_t hash[32];
    long started=now();
    crypto_argon2(hash,32,work,(crypto_argon2_config){CRYPTO_ARGON2_ID,MEMORY_KIB,2,1},
                  (crypto_argon2_inputs){(const uint8_t *)password,a ? a->salt : dummy,
                                        (unsigned)strlen(password),16},crypto_argon2_no_extras);
    print("Argon2 KiB=%u ticks=%u",MEMORY_KIB,(unsigned)(now()-started));
    bool match = a && !crypto_verify32(hash,a->hash);
    crypto_wipe(hash,sizeof(hash));
    return match;
}
int authenticate(struct session *s, unsigned node, struct body *b) {
    unsigned id = 0;
    if (username(b->name))
        for (unsigned i=1; i<USERS; i++)
            if (!strcmp(b->name,users[i].name))
                id = i;
    struct account *a = users+id;
    uint64_t time = call(WALL_TIME,0,0);
    bool locked = id && time < a->locked;
    bool match = !locked && verify(id ? a : NULL, b->secret);
    crypto_wipe(b->secret,sizeof(b->secret));
    bool ok = match && a->enabled;
    struct record r = {.action=ok ? SIGNED_IN : FAILED_LOGIN,.station=node,
                       .target=id,.actor=ok ? id : 0,.operation=LOGIN};
    if (id) {
        r.data.login.failures = a->failures;
        r.data.login.locked = a->locked;
        if (ok) {
            r.data.login.failures = 0;
            r.data.login.locked = 0;
        } else if (!locked && ++r.data.login.failures >= 3) {
            r.data.login.failures = 0;
            r.data.login.locked = time+30;
            locked = true;
        }
    }
    r.result = ok ? SUCCESS : locked ? LOCKED : LOGIN_FAILED;
    if (!commit(&r))
        return UNAVAILABLE;
    if (!ok)
        return r.result;
    s->user = id;
    random_bytes(s->token, sizeof(s->token));
    s->active = s->created = now();
    return SUCCESS;
}
bool expired(const struct session *s) {
    return s->user && (now()-s->active >= idle*500 || now()-s->created >= lifetime*500 ||
                       !users[s->user].enabled);
}
int authorize(struct session *s, struct body *b) {
    if (!s->user || crypto_verify32(s->token,b->session))
        return NO_AUTH;
    if (expired(s))
        return EXPIRED;
    return SUCCESS;
}
bool invalidate(struct session *s, unsigned node, unsigned action) {
    unsigned user = s->user;
    crypto_wipe(s,sizeof(*s));
    return !user || commit(&(struct record){.action=action,.actor=user,.station=node});
}
bool confirm(unsigned user, struct body *b, unsigned node) {
    struct account *a = users+user;
    long epoch = call(WALL_TIME,0,0);
    if (a->locked > (uint64_t)epoch)
        return false;
    bool ok = verify(a,b->secret);
    crypto_wipe(b->secret,sizeof(b->secret));
    if (!ok) {
        struct record r = {.action=FAILED_LOGIN,.actor=user,.target=user,.station=node,
                           .operation=b->op,.result=LOGIN_FAILED};
        r.data.login.failures = a->failures+1;
        if (r.data.login.failures >= 3) {
            r.data.login.failures = 0;
            r.data.login.locked = epoch+30;
        }
        commit(&r);
    }
    return ok;
}
