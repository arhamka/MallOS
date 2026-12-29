// Two packed channels per multiply. The endpoints are exact.
color blend(color a,color b,unsigned weight) {
    if (weight>=256) return b;
    unsigned w=256-weight;
    return ((((a&0xff00ff)*w+(b&0xff00ff)*weight)>>8)&0xff00ff)
         | ((((a&0xff00)*w+(b&0xff00)*weight)>>8)&0xff00);
}

static void wash(int x,int y,color src,unsigned alpha) {
    if ((unsigned)x<(unsigned)canvas.w && (unsigned)y<(unsigned)canvas.h) {
        color *p=canvas.pixels+y*canvas.w+x;
        *p=blend(*p,src,alpha);
    }
}

// Cache 4x4 coverage of each circular corner, share across all orientations.
static unsigned coverage(int r,int x,int y) {
    static unsigned char cache[25][24][24];
    if (x>=r || y>=r) return 256;
    unsigned char *slot=&cache[r][y][x];
    if (!*slot) {
        int count=0;
        for (int i=1;i<8;i+=2)
            for (int j=1;j<8;j+=2) {
                int a=8*(r-x)-i,b=8*(r-y)-j;
                count+=a*a+b*b<=64*r*r;
            }
        *slot=count+1;
    }
    return (*slot-1)*16;
}

void rounded(box b,int r,color top,color bottom,color edge,unsigned alpha) {
    if (b.w<=0 || b.h<=0 || b.w>8192 || b.h>8192 ||
        b.x < -8192 || b.y < -8192 || b.x>=canvas.w || b.y>=canvas.h) return;
    if (r>24) r=24;
    if (r>b.w/2) r=b.w/2;
    if (r>b.h/2) r=b.h/2;
    if (r<1) { fill(b,top); return; }
    if (alpha>256) alpha=256;
    for (int y=0;y<b.h;y++) {
        int v=y<b.h/2 ? y:b.h-y-1;
        color mid=blend(top,bottom,256*y/b.h);
        color stripe=v ? mid:edge;
        if (alpha==256)
            fill((box){b.x+r,b.y+y,b.w-2*r,1},stripe);
        else
            for (int i=r;i<b.w-r;i++) wash(b.x+i,b.y+y,stripe,alpha);
        for (int x=0;x<r;x++) {
            unsigned outer=coverage(r,x,v);
            if (!outer) continue;
            unsigned inner=x && v ? coverage(r-1,x-1,v-1):0;
            color c=blend(edge,mid,inner*256/outer);
            wash(b.x+x,b.y+y,c,outer*alpha/256);
            wash(b.x+b.w-1-x,b.y+y,c,outer*alpha/256);
        }
    }
}
void floating(box b,color bg) {
    for (int s=SHADOW;s>=2;s-=2)
        rounded((box){b.x-s,b.y+2,b.w+s*2,b.h+s*2},SHEET_RADIUS+s,0,0,0,54);
    rounded(b,SHEET_RADIUS,blend(bg,GLASS,60),bg,theme(0x55555b,0x354761),256);
}
void toggle(int x,int y,bool on,bool focus) {
    color c=on ? theme(0x0a84ff,ACCENT):EDGE;
    rounded((box){x,y,44,24},12,c,c,focus ? TEXT:c,256);
    rounded((box){x+(on ? 23:3),y+4,18,18},9,INK,INK,INK,80);
    rounded((box){x+(on ? 23:3),y+3,18,18},9,TEXT,TEXT,TEXT,256);
}
void slider(box b,unsigned value,color ink) {
    if (b.w<=0 || b.w>8192) return;
    if (value>100) value=100;
    int x=b.w*value/100,y=b.y+b.h/2;
    rounded((box){b.x,y-3,b.w,6},3,EDGE,EDGE,EDGE,256);
    rounded((box){b.x,y-3,x,6},3,ink,ink,ink,256);
    rounded((box){b.x+x-9,y-9,18,18},9,TEXT,TEXT,ink,256);
}
bool reduced_motion;
// Cubic ease-out in 500 Hz guest clock ticks, 0..256 inclusive.
unsigned ease(long start,long t,unsigned duration) {
    if (reduced_motion || !duration) return 256;
    if (t<=start) return 0;
    unsigned long elapsed=(unsigned long)t-(unsigned long)start;
    if (elapsed>=duration) return 256;
    unsigned remaining=256-elapsed*256/duration;
    return 256-(remaining*remaining*remaining+65535)/65536;
}
