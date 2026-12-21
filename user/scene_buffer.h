#pragma once
#include "raster.h"
enum { VW=726,VH=410, PIXELS3=VW*VH };
static bool unavailable;
static struct sample3 *samples;
static color *scene;
static bool allocate3(void) {
    if (unavailable) return false;
    if (samples) return true;
    size_t bytes=PIXELS3*(sizeof(*samples)+sizeof(*scene));
    long first=0;
    for (size_t offset=0;offset<bytes;offset+=4096) {
        long page=call(GROW,4096,0);
        if (!offset) first=page;
        if (page<0 || (unsigned long)page!=first+offset) {
            unavailable=true;
            return false;
        }
    }
    samples=(void *)first;
    scene=(void *)(samples+PIXELS3);
    print("Twin allocated bytes=%u",(unsigned)((bytes+4095)&~4095ul));
    return true;
}
