#include "energy.h"
#include <string.h>

// One aligned, journaled write for all eight independent loads.
struct bucket {
    uint32_t magic, number, utc, mask;
    struct reading samples[AREAS];
    uint8_t reserved[16],hash[32];
};
_Static_assert(sizeof(struct bucket)==256,"meter retention");
static struct bucket ring[ENERGY_SLOTS];
static unsigned latest, updated;
static long due;
static int file;
struct reading live_power[AREAS];
static struct source {
    unsigned epoch, ms, previous, candidate, streak;
    bool valid;
} sources[AREAS];

bool energy_open(void) {
    if (!extended)
        return true;
    file=open_file("/data/energy",F_CREATE|F_WRITE);
    struct info meta;
    if (file<0 || stat_file(file,&meta) || meta.size>sizeof(ring) || meta.size%256)
        return false;
    for (unsigned off=0;off<meta.size;) {
        unsigned count=meta.size-off;
        if (count>4096) count=4096;
        if (read_file(file,(char *)ring+off,count)!=count)
            return false;
        off+=count;
    }
    unsigned used=meta.size/256;
    for (unsigned i=0;i<used;i++) {
        const struct bucket *r=ring+i;
        uint8_t hash[32];
        digest(r,offsetof(struct bucket,hash),hash);
        if (r->magic!=0x31574f50 || !r->number || (r->number-1)%ENERGY_SLOTS!=i ||
            r->utc<1704067200 || r->mask>=256 || crypto_verify32(r->hash,hash))
            return false;
        if (r->number>latest) latest=r->number;
    }
    if ((latest<ENERGY_SLOTS ? latest:ENERGY_SLOTS)!=used)
        return false;
    for (unsigned j=0;j<used;j++)
        if (ring[(latest-j-1)%ENERGY_SLOTS].number!=latest-j)
            return false;
    if (latest)
        for (unsigned i=0;i<AREAS;i++)
            live_power[i].total=ring[(latest-1)%ENERGY_SLOTS].samples[i].total;
    due=now()+5000;
    print("Energy replay buckets=%u latest=%u",used,latest);
    return true;
}
void energy_reset(void) {
    memset(sources,0,sizeof(sources));
}
bool energy_receive(unsigned id, unsigned watts, const uint8_t *payload, unsigned *level) {
    unsigned i=(id-BASE_PLACES-1)/3;
    struct reading *r=live_power+i;
    struct source *s=sources+i;
    uint32_t epoch, ms;
    memcpy(&epoch,payload,4);
    memcpy(&ms,payload+4,4);
    if (!epoch || epoch<s->epoch || (epoch==s->epoch && ms<=s->ms))
        return false;
    unsigned elapsed=epoch==s->epoch ? ms-s->ms:0;
    s->epoch=epoch;
    s->ms=ms;
    // Negative signed watts arrive as out-of-range u32. Never integrate
    // either side of a bad sample, a source reset or a communication gap.
    if (watts>100000) {
        s->valid=false;
        s->streak=0;
        *level=3;
        return false;
    }
    if (s->valid && devices[id].health==FRESH && elapsed && elapsed<=2000) {
        uint64_t increment=(uint64_t)s->previous*elapsed;
        if (increment>UINT64_MAX-r->total)
            return false;
        r->total+=increment;
        r->delta+=increment;
    } else
        s->streak=0;
    s->valid=true;
    s->previous=r->watts=watts;
    if (watts>r->peak) r->peak=watts;
    updated|=1u<<i;
    unsigned candidate=watts>=places[id].unit ? 2 : watts>=places[id].category ? 1:0;
    if (candidate!=s->candidate) {
        s->candidate=candidate;
        s->streak=0;
    }
    if (s->streak<3) ++s->streak;
    *level=s->streak==3 ? candidate:devices[id].bits;
    return true;
}

bool energy_flush(void) {
    if (!extended || now()<due)
        return true;
    due=now()+5000;
    long utc=call(WALL_TIME,0,0);
    if (utc<1704067200 || latest==UINT32_MAX)
        return false;
    struct bucket r={.magic=0x31574f50,.number=latest+1,.utc=utc,.mask=updated};
    memcpy(r.samples,live_power,sizeof(live_power));
    digest(&r,offsetof(struct bucket,hash),r.hash);
    unsigned slot=latest%ENERGY_SLOTS;
    if (call(SEEK_FILE,file,slot*256)<0 || write_file(file,&r,sizeof(r))!=sizeof(r))
        return false;
    ring[slot]=r;
    latest++;
    updated=0;
    for (unsigned i=0;i<AREAS;i++) {
        live_power[i].peak=0;
        live_power[i].delta=0;
    }
    print("Energy bucket=%u mask=%u watts=%u delta=%u",latest,r.mask,r.samples[0].watts,
          (unsigned)r.samples[0].delta);
    return true;
}

unsigned energy_query(const struct body *q, struct body *b) {
    if (q->value || q->status || q->timestamp || q->after)
        return BAD_FRAME;
    if (!q->target) {
        b->target=latest;
        for (unsigned i=0;i<AREAS;i++)
            if (fresh(BASE_PLACES+1+i*3) && sources[i].valid)
                b->status|=1u<<i;
        memcpy(b->data,live_power,sizeof(live_power));
    } else {
        if (q->target>latest || latest-q->target>=ENERGY_SLOTS)
            return CONFLICT;
        const struct bucket *r=&ring[(q->target-1)%ENERGY_SLOTS];
        b->target=latest-q->target+1<ENERGY_SLOTS ? q->target-1:0;
        b->timestamp=r->utc;
        b->status=r->mask;
        memcpy(b->data,r->samples,sizeof(r->samples));
    }
    b->value=AREAS;
    return SUCCESS;
}
