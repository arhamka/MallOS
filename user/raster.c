#include "raster.h"
typedef struct vector3 vec;
typedef struct point3 point;
typedef struct viewport view;
enum { NEAR=64, DISTANCE=1250, LIMIT=4096 };

// Fold to [-pi/2,pi/2]. Odd Taylor polynomial through ninth order.
static float sine(int degrees) {
    int a=degrees%360;
    if (a<0) a+=360;
    if (a>180) a-=360;
    if (a>90) a=180-a;
    if (a< -90) a= -180-a;
    float t=a*0.01745329252f,t2=t*t;
    return t*(1+t2*(-1.f/6+t2*(1.f/120+t2*(-1.f/5040+t2/362880))));
}
static bool bounded(int n,int limit) { return n>=-limit && n<=limit; }
static bool valid(point p) { return bounded(p.x,LIMIT) && bounded(p.y,LIMIT) && bounded(p.z,LIMIT); }
static float dot(vec a,point p) { return a.x*p.x+a.y*p.y+a.z*p.z; }
static vec transform(const view *v,point p) {
    return (vec){dot(v->axis[0],p),dot(v->axis[1],p),DISTANCE-dot(v->axis[2],p)};
}
static vec project(const view *v,vec p) {
    float k=v->ortho ? v->focus/DISTANCE:v->focus/p.z;
    return (vec){v->cx+p.x*k,v->cy+p.y*k,v->ortho ? (20000-p.z)*32768:17179869184.f/p.z};
}
bool begin3(view *v,struct surface s,box b,struct sample3 *buf,size_t capacity,struct camera3 c) {
    *v=(view){0};
    if (!buf || !s.pixels || s.w<=0 || s.w>2048 || s.h<=0 || s.h>1536 ||
        b.w<=0 || b.h<=0 || b.x<0 || b.y<0 || b.x>s.w-b.w || b.y>s.h-b.h ||
        (size_t)b.w*b.h>capacity || !bounded(c.pan_x,2048) || !bounded(c.pan_y,2048) ||
        c.scale<10 || c.scale>400 || !bounded(c.tilt,90)) return false;
    float a=sine(c.yaw),d=sine(c.yaw%360+90),e=sine(c.tilt),f=sine(90-c.tilt);
    v->axis[0]=(vec){d,-a,0};
    v->axis[1]=(vec){a*e,d*e,-f};
    v->axis[2]=(vec){a*f,d*f,e};
    v->cx=b.w*.5f+c.pan_x;
    v->cy=b.h*.5f+c.pan_y;
    v->focus=c.scale*12.5f;
    v->ortho=c.ortho;
    v->bounds=b;
    v->buffer=buf;
    v->surface=s;
    memset(buf,0,(size_t)b.w*b.h*sizeof(*buf));
    return true;
}
// After beginning a half-size viewport, scale the full-size camera
// around its new center. Keep subpixel pan and the original near plane.
void half_scale3(view *v) {
    v->cx=(v->cx+v->bounds.w*.5f)*.5f;
    v->cy=(v->cy+v->bounds.h*.5f)*.5f;
    v->focus*=.5f;
}
unsigned pick3(const view *v,int x,int y) {
    box b=v->bounds;
    if (x<b.x || y<b.y || x>=b.x+b.w || y>=b.y+b.h) return 0;
    return v->buffer[(y-b.y)*b.w+x-b.x].id;
}
struct vertex { long x,y,z; };
typedef struct vertex vertex;
static vertex snap(vec p) {
    return (vertex){(long)(p.x*16),(long)(p.y*16),(long)p.z};
}
static long edge(vertex a,vertex b,long x,long y) {
    return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);
}
static int low(int a,int b) { return a<b?a:b; }
static int high(int a,int b) { return a>b?a:b; }

// Positive screen-space winding is front facing. Four subpixel bits
// keep the edge arithmetic integral even on software-emulated CPUs.
static void raster(view *v,vec pa,vec pb,vec pc,color ink,unsigned id) {
    vertex a=snap(pa),b=snap(pb),c=snap(pc);
    long area=edge(a,b,c.x,c.y);
    if (area<=0) return;
    box r=v->bounds;
    int x0=high(0,low(a.x,low(b.x,c.x))/16),x1=low(r.w-1,high(a.x,high(b.x,c.x))/16);
    int y0=high(0,low(a.y,low(b.y,c.y))/16),y1=low(r.h-1,high(a.y,high(b.y,c.y))/16);
    if (x1<x0 || y1<y0) return;
    v->triangles++;
    long du=(b.y-c.y)*16,dw=(c.y-a.y)*16,dt=(a.y-b.y)*16;
    for (int y=y0;y<=y1;y++) {
        long left=x0*16+8,top=y*16+8;
        long u=edge(b,c,left,top),w=edge(c,a,left,top),t=edge(a,b,left,top);
        struct sample3 *row=v->buffer+y*r.w;
        color *pixels=v->surface.pixels+(r.y+y)*v->surface.w+r.x;
        for (int x=x0;x<=x1;x++,u+=du,w+=dw,t+=dt) {
            if ((u|w|t)<0) continue;
            // Accepted barycentrics are nonnegative and sum to area.
            // Avoid large products for geometry very close to the camera.
            unsigned depth=area<(1L<<32) ? (u*a.z+w*b.z+t*c.z)/area:
                (unsigned)((u*pa.z+w*pb.z+t*pc.z)/area);
            if (depth>row[x].depth) {
                row[x]=(struct sample3){depth,id};
                pixels[x]=ink;
            }
        }
    }
}
static void clip_triangle(view *v,vec a,vec b,vec c,color ink,unsigned id) {
    vec input[3]={a,b,c},out[4];
    unsigned n=0;
    for (int i=0;i<3;i++) {
        vec p=input[i],q=input[(i+1)%3];
        if (p.z>=NEAR) out[n++]=project(v,p);
        if ((p.z>=NEAR)!=(q.z>=NEAR)) {
            float t=(NEAR-p.z)/(q.z-p.z);
            out[n++]=project(v,(vec){p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),NEAR});
        }
    }
    for (unsigned i=2;i<n;i++) raster(v,out[0],out[i-1],out[i],ink,id);
}
void triangle3(view *v,point a,point b,point c,color ink,unsigned id) {
    if (!v->buffer || !valid(a) || !valid(b) || !valid(c)) return;
    clip_triangle(v,transform(v,a),transform(v,b),transform(v,c),ink,id);
}
static color shade(color c,unsigned n) {
    return (((c&0xff00ff)*n>>8)&0xff00ff)|(((c&0xff00)*n>>8)&0xff00);
}
void block3(view *v,point p,point extent,color ink,unsigned id) {
    if (!v->buffer || !valid(p) || !valid(extent) ||
        extent.x<1 || extent.y<1 || extent.z<1) return;
    point q={p.x+extent.x,p.y+extent.y,p.z+extent.z};
    if (!valid(q)) return;
    vec points[8];
    for (int i=0;i<8;i++)
        points[i]=transform(v,(point){i&1?q.x:p.x,i&2?q.y:p.y,i&4?q.z:p.z});
    // Unit cube translated and scaled by the two corners. Ambient plus
    // a fixed light from the upper left, precomputed for its six normals.
    static const unsigned faces[][5]={
        {4,5,7,6,256},{0,2,3,1,106},{0,1,5,4,184},
        {2,6,7,3,146},{0,4,6,2,203},{1,3,7,5,125}
    };
    for (unsigned i=0;i<6;i++) {
        const unsigned *f=faces[i];
        color c=shade(ink,f[4]);
        vec a=points[f[0]],b=points[f[1]],d=points[f[2]],e=points[f[3]];
        clip_triangle(v,a,b,d,c,id);
        clip_triangle(v,a,d,e,c,id);
    }
}
void marker3(view *v,point p,int radius,color fill,color rim,unsigned id) {
    if (!v->buffer || !valid(p) || radius<2 || radius>32) return;
    vec q=transform(v,p);
    if (q.z<NEAR) return;
    q=project(v,q);
    box b=v->bounds;
    for (int j=-radius;j<=radius;j++)
        for (int i=-radius;i<=radius;i++) {
            int x=(int)q.x+i,y=(int)q.y+j,r=i*i+j*j;
            if (r>radius*radius || (unsigned)x>=(unsigned)b.w || (unsigned)y>=(unsigned)b.h) continue;
            struct sample3 *hit=v->buffer+y*b.w+x;
            if (hit->depth>q.z) continue;
            *hit=(struct sample3){q.z,id};
            v->surface.pixels[(b.y+y)*v->surface.w+b.x+x]=r>(radius-2)*(radius-2) ? rim:fill;
        }
}
