#include "raster.h"
#ifndef GUEST
#include <stdio.h>
#define VERIFY(e) do { if (!(e)) { fprintf(stderr,"failed on line %d\n",__LINE__); return false; } } while (0)
#else
#define VERIFY(e) do { if (!(e)) return false; } while (0)
#endif
bool raster_checks(void) {
    static struct sample3 buffer[64*64];
    static unsigned pixels[66*66];
    struct viewport v;
    struct surface s={pixels,66,66};
    box r={1,1,64,64};
    struct camera3 c={0,90,100,0,0,true};
    VERIFY(!begin3(&v,s,r,buffer,4095,c));
    VERIFY(!begin3(&v,s,r,NULL,4096,c));
    VERIFY(!begin3(&v,s,(box){0,0,INT32_MAX,1},buffer,4096,c));
    VERIFY(!begin3(&v,s,r,buffer,4096,(struct camera3){.scale=INT32_MAX}));
    VERIFY(!pick3(&v,INT32_MAX,INT32_MIN));
    for (int mode=0;mode<2;mode++) {
        c.ortho=mode;
        VERIFY(begin3(&v,s,r,buffer,4096,c));
        struct point3 p={-15,-15,0},q={15,-15,0},t={0,15,0};
        triangle3(&v,p,t,q,1,2);
        triangle3(&v,p,p,t,1,3);
        triangle3(&v,p,q,(struct point3){INT32_MIN,0,0},1,4);
        marker3(&v,p,INT32_MAX,1,1,3);
        block3(&v,p,(struct point3){1,INT32_MAX,1},1,4);
        block3(&v,p,(struct point3){1,-1,1},1,4);
        block3(&v,(struct point3){4095,0,0},(struct point3){10,10,10},1,4);
        VERIFY(v.triangles==0 && !pick3(&v,18,18));
        triangle3(&v,p,q,t,1,5);
        VERIFY(pick3(&v,33,33)==5);
        block3(&v,(struct point3){-10,-10,10},(struct point3){20,20,5},0xff00ff,6);
        triangle3(&v,p,q,t,1,7);
        marker3(&v,(struct point3){0,0,0},4,1,2,8);
        VERIFY(pick3(&v,33,33)==6 && pixels[33*66+33]==0xff00ff);
        marker3(&v,(struct point3){0,0,20},4,3,2,9);
        VERIFY(pick3(&v,33,33)==9 && pick3(&v,-1,4)==0);
        p.z=q.z=t.z=1400;
        unsigned before=v.triangles;
        triangle3(&v,p,q,t,1,10);
        VERIFY(v.triangles==before);
        p.z=q.z=1100;
        t.z=1210; // Behind the near plane, with the clipped base still covering centre.
        triangle3(&v,p,q,t,1,11);
        VERIFY(v.triangles>before && pick3(&v,33,33)==11);
        struct camera3 half=c;
        half.pan_x=8;
        half.pan_y=-6;
        VERIFY(begin3(&v,s,(box){1,1,32,32},buffer,1024,half));
        half_scale3(&v);
        marker3(&v,(struct point3){0,0,0},3,1,2,12);
        VERIFY(pick3(&v,21,14)==12 && !pick3(&v,25,11));
    }
    for (int i=0;i<66;i++)
        VERIFY(!pixels[i] && !pixels[65*66+i] && !pixels[i*66] && !pixels[i*66+65]);
    return true;
}
#ifndef GUEST
#include <assert.h>
#include <stdio.h>
int main(void) {
    assert(raster_checks());
    static struct sample3 b[1024];
    static unsigned pixels[1024];
    struct viewport v;
    for (int i=-360;i<=360;i++) {
        struct camera3 c={i,45,120,i%25,0,i%2};
        assert(begin3(&v,(struct surface){pixels,32,32},(box){0,0,32,32},b,1024,c));
        block3(&v,(struct point3){-50,-50,-50},(struct point3){100,100,100},0x111111,1);
        assert(pick3(&v,16,16)==1);
    }
    puts("PASS projection, depth, culling, near clip, invalid inputs, bounds and 721 camera positions");
}
#endif
