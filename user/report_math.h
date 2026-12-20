#pragma once
#include "client.h"

static inline bool within(unsigned time,unsigned now,unsigned period) {
    return time<=now && now-time<=period;
}
struct trend {
    uint64_t integral;
    unsigned peak,points,gaps,live,online,total,values[ENERGY_SLOTS],times[ENERGY_SLOTS];
};
static inline void measure_trend(struct trend *t,const struct mall_cache *cache,unsigned mask,unsigned period) {
    for (unsigned i=0;i<AREAS;i++) {
        if (!(mask&(1u<<i))) continue;
        t->total++;
        if (cache->power.mask&(1u<<i)) {
            t->live+=cache->power.power[i].watts;
            t->online++;
        }
    }
    if (!mask) return;
    for (unsigned j=ENERGY_SLOTS;j;j--) {
        if (j>cache->power.number) continue;
        unsigned n=cache->power.number-j+1;
        const struct interval_sample *s=cache->samples+n%ENERGY_SLOTS;
        if (s->number!=n || !within(s->time,cache->power.time,period)) continue;
        unsigned watts=0;
        for (unsigned i=0;i<AREAS;i++) {
            if (!(mask&s->mask&(1u<<i))) continue;
            watts+=s->power[i].watts;
            t->integral+=s->power[i].delta;
        }
        // A missing area makes the aggregate point incomplete.
        if ((s->mask&mask)!=mask) {
            t->gaps++;
            continue;
        }
        if (watts>t->peak) t->peak=watts;
        t->times[t->points]=s->time;
        t->values[t->points++]=watts;
    }
}
