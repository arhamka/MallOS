#include "energy.h"
#include <string.h>

struct account users[USERS];
struct station stations[STATIONS+1];
struct entry history[HISTORY];
uint64_t sequence;
unsigned journal_errors,commit_max;
unsigned interval, idle, lifetime, successes, failures;
static int fd;
static uint8_t tip[32];
static const char *const actions[LAST_ACTION] = {
    "Unknown", "Server configured", "Account updated", "Workstation enrolled",
    "Workstation revoked", "Core Server started", "Workstation online",
    "Workstation offline", "User signed in", "Login failed", "User signed out",
    "Permission denied", "Session expired", "Connection lost", "Heartbeat checkpoint",
    "Workstation rejected", "Audit queried", "Session revoked",
    "Plan item registered", "Mall plan sealed",
    "State changed", "Incident opened", "Acknowledged", "Resolved", "Command pending",
    "Command result", "Camera viewed", "Registry changed", "Area registered", "Areas sealed",
    "Schedule updated", "Schedule failed", "Listing changed",
    "Product created", "Product edited", "Stock added", "Stock removed", "Product archived"
};
const char *description(unsigned action) {
    return action < LAST_ACTION ? actions[action] : actions[0];
}
bool username(const char *s) {
    if (!s[0] || s[31])
        return false;
    for (; *s; ++s)
        if (!((*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s=='-' || *s=='_'))
            return false;
    return true;
}
static bool valid(const struct record *r, uint64_t expected, const uint8_t *previous) {
    if (r->version != 1 || r->magic != 0x42444c4d || r->seq != expected ||
        r->time < 1704067200 || !r->action || r->action >= LAST_ACTION ||
        r->station > STATIONS || r->actor >= USERS || r->result > UNAVAILABLE ||
        crypto_verify32(previous, r->prev))
        return false;
    if (r->action>=PRODUCT_ADD && r->action<=PRODUCT_ARCHIVE) return valid_stock(r);
    const struct account *a = &r->data.user;
    const struct station *s = &r->data.device;
    unsigned id = r->target;
    switch (r->action) {
    case SHOP_EDIT: return valid_listing(r);
    case TIMER_EDIT: case TIMER_MISSED: return valid_timer(r);
    case AREA_ADDED:
        return sealed && !extended && r->operation==2 && id==r->data.place.id &&
               r->data.place.kind>=METER && valid_place(&r->data.place,places+1,place_count);
    case AREAS_READY:
        return sealed && !extended && r->operation==2 && id==EXTENDED_PLACES && place_count==id;
    case PLACE_ADDED:
        return !sealed && r->data.place.kind<=DOOR && r->operation==1 && id==r->data.place.id &&
               valid_place(&r->data.place,places+1,place_count);
    case PLAN_READY:
        if (!id || sealed || r->operation!=1 || id!=place_count)
            return false;
        for (unsigned u=1; u<USERS; u++)
            if (users[u].shop && !has_unit(users[u].shop))
                return false;
        return true;
    case CONFIGURED:
        return r->seq == 1 && r->data.config.interval == 2 &&
               r->data.config.idle && r->data.config.idle <= 3600 &&
               r->data.config.lifetime >= r->data.config.idle && r->data.config.lifetime <= 86400;
    case SIGNED_IN: case FAILED_LOGIN:
        return id < USERS && (id == 0 ? r->action == FAILED_LOGIN : !!users[id].name[0]) &&
               r->data.login.failures < 3;
    case ACCOUNT:
        if (!id || id >= USERS || !username(a->name) || !a->role || a->role > TENANT ||
            (sealed && a->shop && !has_unit(a->shop)) || a->enabled > 1 || ((a->role == TENANT) != !!a->shop))
            return false;
        for (unsigned i=1; i<USERS; i++)
            if (id != i && !strcmp(users[i].name, a->name))
                return false;
        return !users[id].name[0] || !strcmp(users[id].name,a->name);
    case ENROLLED: case REVOKED:
        if (id < 2 || id > STATIONS || !username(s->name) || s->role != 2 ||
            s->enabled != (r->action == ENROLLED) || !crypto_verify32(s->pin, (uint8_t[32]){0}))
            return false;
        for (unsigned i=2; i<=STATIONS; i++)
            if (id != i && (!crypto_verify32(stations[i].pin,s->pin) ||
                            !strcmp(stations[i].name,s->name)))
                return false;
        return true;
    default:
        if (r->action>=STATE_CHANGE && r->action<=DEVICE_POLICY)
            return state_valid(r);
        return !!interval;
    }
}
static struct entry summary(const struct record *r) {
    return (struct entry){r->seq,r->time,r->action,r->actor,r->station,r->target,r->result,r->operation};
}
static void apply(const struct record *r) {
    if (r->action>=STATE_CHANGE && r->action<=DEVICE_POLICY)
        state_apply(r);
    activity_apply(r);
    sequence = r->seq;
    memcpy(tip,r->hash,32);
    history[sequence%HISTORY] = summary(r);
    if (r->action>=PRODUCT_ADD && r->action<=PRODUCT_ARCHIVE) stock_apply(r);
    if (r->station)
        stations[r->station].seen = r->time;
    switch (r->action) {
    case TIMER_EDIT: case TIMER_MISSED:
        timer_apply(r);
        break;
    case SHOP_EDIT:
        listings[r->target]=r->data.listing;
        break;
    case AREAS_READY:
        extended=true;
        break;
    case AREA_ADDED:
    case PLACE_ADDED:
        places[++place_count]=r->data.place;
        break;
    case PLAN_READY:
        sealed=true;
        break;
    case CONFIGURED:
        interval = r->data.config.interval;
        idle = r->data.config.idle;
        lifetime = r->data.config.lifetime;
        break;
    case ACCOUNT:
        users[r->target] = r->data.user;
        break;
    case ENROLLED: case REVOKED:
        stations[r->target] = r->data.device;
        break;
    case SIGNED_IN: case FAILED_LOGIN:
        if (r->action == SIGNED_IN)
            successes++;
        else
            failures++;
        if (r->target) {
            users[r->target].failures = r->data.login.failures;
            users[r->target].locked = r->data.login.locked;
            if (r->action == SIGNED_IN)
                users[r->target].login = r->time;
        }
        break;
    }
}
static bool authentic(const struct record *r) {
    uint8_t hash[32];
    digest(r, offsetof(struct record, hash), hash);
    return !crypto_verify32(hash, r->hash);
}
// The MallFS2 atomic write limit is 4096 bytes. Each row keeps its
// original wire format, hash link and sequence. The only allowed dependent
// pair is a pending device observation followed by its exact confirmation.
static bool confirmation_pair(const struct record *observation,const struct record *result) {
    struct state expected=observation->data.state;
    if (observation->action!=STATE_CHANGE || expected.outcome!=PENDING ||
        result->target!=observation->target || result->actor!=expected.requester ||
        result->station!=expected.station || result->operation!=expected.request ||
        result->result!=SUCCESS) return false;
    expected.version++;
    expected.outcome=CONFIRMED;
    return !memcmp(&expected,&result->data.state,sizeof(expected));
}
bool commit_records(struct record *rows,unsigned count) {
    if (!count || count>RECORD_LIMIT || sequence>UINT64_MAX-count) return false;
    for (unsigned i=0;i<count;i++) {
        struct record *r=rows+i;
        if (count==2 && i==1 && r->action==OUTCOME) {
            if (!confirmation_pair(rows,r)) return false;
        } else if (count>1) {
            if (r->action!=STATE_CHANGE && r->action!=INCIDENT_OPEN) return false;
            for (unsigned j=0;j<i;j++)
                if (rows[j].target==r->target) return false;
        }
        r->magic=0x42444c4d;
        r->version=1;
        r->seq=sequence+i+1;
        r->time=call(WALL_TIME,0,0);
        if (r->action>=PRODUCT_ADD && r->action<=PRODUCT_ARCHIVE) {
            r->data.product.modified=r->time;
            if (r->action==PRODUCT_ADD) r->data.product.created=r->time;
        }
        const uint8_t *previous=i ? rows[i-1].hash:tip;
        memcpy(r->prev,previous,32);
        if (!valid(r,sequence+i+1,previous)) return false;
        digest(r,offsetof(struct record,hash),r->hash);
    }
    unsigned bytes=count*sizeof(*rows);
    unsigned long started=__builtin_readcyclecounter();
    long start=now();
    if (write_file(fd,rows,bytes) != bytes) {
        ++journal_errors;
        return false;
    }
    unsigned elapsed=now()-start;
    unsigned long cycles=__builtin_readcyclecounter()-started;
    if (cycles>30000000 || rows->action==SIGNED_IN)
        print("Journal action=%u kcycles=%u ticks=%u",rows->action,(unsigned)(cycles/1000),elapsed);
    if (elapsed>commit_max) commit_max=elapsed;
    for (unsigned i=0;i<count;i++) apply(rows+i);
    return true;
}
bool commit(struct record *r) {
    return commit_records(r,1);
}
bool audit_lookup(uint64_t seq, struct entry *out) {
    struct record r;
    if (!seq || seq > sequence)
        return false;
    int reader = open_file("/data/core",0);
    if (reader < 0)
        return false;
    bool ok = call(SEEK_FILE,reader,(seq-1)*sizeof(r)) >= 0 &&
              read_file(reader,&r,sizeof(r)) == sizeof(r) && authentic(&r) && r.seq == seq;
    close_file(reader);
    if (ok)
        *out = summary(&r);
    else ++journal_errors;
    crypto_wipe(&r,sizeof(r));
    return ok;
}

static bool bootstrap(void) {
    struct {
        uint32_t magic, idle, lifetime, count;
        struct account accounts[6];
    } initial;
    if (call(BOOTSTRAP,(long)&initial,sizeof(initial)) != sizeof(initial) ||
        initial.magic != 0x31434341 || initial.count != 6)
        return false;
    if (!sequence && !commit(&(struct record){
            .action=CONFIGURED,.data.config={2,initial.idle,initial.lifetime}}))
        return false;
    for (unsigned i=0; i<initial.count; i++)
        if (!users[i+1].name[0] && !commit(&(struct record){
                .action=ACCOUNT,.target=i+1,.data.user=initial.accounts[i]}))
            return false;
    crypto_wipe(&initial,sizeof(initial));
    for (unsigned id=2; id<=STATIONS; id++) {
        if (stations[id].name[0] || !crypto_verify32(pins[id-1],(uint8_t[32]){0}))
            continue;
        struct record r = {.action=ENROLLED,.target=id,
                           .data.device={.name="ws-00",.enabled=1,.role=2}};
        r.data.device.name[3] += id/10;
        r.data.device.name[4] += id%10;
        memcpy(r.data.device.pin,pins[id-1],32);
        if (!commit(&r))
            return false;
    }
    return true;
}
bool database(void) {
    struct capacity space;
    if (call(CAPACITY,(long)&space,0) || space.version != 2)
        return false;
    fd = open_file("/data/core", F_CREATE|F_WRITE);
    struct info meta;
    if (fd < 0 || stat_file(fd,&meta) || meta.size % sizeof(struct record))
        return false;
    struct record batch[16];
    bool initialized = false;
    for (unsigned off=0; off<meta.size;) {
        long n = read_file(fd,batch,sizeof(batch));
        if (n <= 0 || n % sizeof(struct record))
            return false;
        for (unsigned i=0; i<n/sizeof(struct record); ++i) {
            struct record *r = batch+i;
            if (!authentic(r) || !valid(r,sequence+1,tip))
                return false;
            apply(r);
            initialized |= r->action == STARTED;
        }
        off += n;
    }
    crypto_wipe(batch,sizeof(batch));
    print("MallDB replay records=%u",(unsigned)sequence);
    if (!initialized && !bootstrap())
        return false;
    // The database is authoritative after the first committed STARTED.
    for (unsigned id=2; id<=STATIONS; id++) {
        if (stations[id].enabled && crypto_verify32(stations[id].pin,pins[id-1]))
            return false;
        if (!stations[id].enabled)
            memset(pins[id-1],0,32);
    }
    return migrate() && directory_init() && inventory_init() && energy_open() && commit(&(struct record){.action=STARTED});
}
