#include "report_math.h"
#include <assert.h>
#include <stdio.h>

static struct mall_cache cache;
int main(void) {
    assert(within(940,1000,60) && !within(939,1000,60) && !within(1001,1000,60));
    cache.power=(struct interval_sample){.number=361,.time=1000,.mask=1,.power={{.watts=6500}}};
    for (unsigned i=0;i<4;i++) {
        unsigned n=358+i;
        cache.samples[n%ENERGY_SLOTS]=(struct interval_sample){
            .number=n,.time=970+i*10,.mask=i==2 ? 1u:3u,
            .power={{.watts=4000,.delta=40000000},{.watts=i*1000,.delta=i*10000000}}};
    }
    struct trend t={0};
    measure_trend(&t,&cache,3,20);
    assert(t.online==1 && t.live==6500 && t.total==2);
    assert(t.points==2 && t.gaps==1 && t.peak==7000 && t.integral==160000000);
    assert(t.times[0]==980 && t.times[1]==1000 && t.values[0]==5000);
    t=(struct trend){0};
    measure_trend(&t,&cache,1,30);
    assert(t.points==4 && !t.gaps && t.integral==160000000 && t.peak==4000);
    t=(struct trend){0};
    measure_trend(&t,&cache,4,30);
    assert(!t.points && t.gaps==4 && !t.integral && !t.online);
    puts("PASS exact energy, aggregate and isolated peak, wrap, missing intervals and time bounds");
}
