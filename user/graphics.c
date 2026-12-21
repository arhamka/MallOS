#include "graphics.h"
struct surface canvas;
// Face order matches the offline rasterizer. Each cell begins with its advance.
static const int cell_size[FACES] = {20,24,24,40,24,32};
static const int leading[FACES] = {20,23,23,40,22,32};
static unsigned char atlas[452010];
static const unsigned char *faces[FACES];

void graphics(void) {
    long size = call(SCREEN, 0, 0);
    CHECK(size > 0);
    canvas = (struct surface){(color *)0x10000000, (unsigned)size, size >> 32};
    for (int i = 0; i < canvas.w * canvas.h * 4; i += 4096)
        CHECK(call(GROW, 4096, 0) == 0x10000000 + i);
    CHECK(load_file("/boot/assets/atlas", atlas, sizeof(atlas)) == sizeof(atlas));
    size_t offset = 0;
    for (int i=0;i<FACES;i++) {
        faces[i] = atlas + offset;
        int stride = cell_size[i]*cell_size[i]+1;
        offset += 95*stride;
        CHECK(offset <= sizeof(atlas));
        for (int j=0;j<95;j++)
            CHECK(faces[i][stride*j] && faces[i][stride*j] < cell_size[i]);
    }
    CHECK(offset == sizeof(atlas));
}
static int clamp(long v, int limit) {
    return v < 0 ? 0 : v > limit ? limit : v;
}
static box clip(box r) {
    int x = clamp(r.x, canvas.w), y = clamp(r.y, canvas.h);
    return (box){x, y, clamp((long)r.x + r.w, canvas.w) - x, clamp((long)r.y + r.h, canvas.h) - y};
}
void present(box r) {
    r = clip(r);
    if (r.w > 0 && r.h > 0)
        CHECK(!call(PRESENT, (long)&r, 0));
}
void pixel(int x, int y, color c) {
    if ((unsigned)x < (unsigned)canvas.w && (unsigned)y < (unsigned)canvas.h)
        canvas.pixels[y * canvas.w + x] = c;
}
void fill(box r, color c) {
    r = clip(r);
    for (int y = 0; y < r.h; y++)
        for (int x = 0; x < r.w; x++)
            canvas.pixels[(y + r.y) * canvas.w + x + r.x] = c;
}
void border(box r, color c) {
    fill((box){r.x, r.y, r.w, 1}, c);
    fill((box){r.x, r.y + r.h - 1, r.w, 1}, c);
    fill((box){r.x, r.y, 1, r.h}, c);
    fill((box){r.x + r.w - 1, r.y, 1, r.h}, c);
}
void line(int x, int y, int X, int Y, color c) {
    int sx = x < X ? 1 : -1, sy = y < Y ? 1 : -1;
    long dx = ((long)X - x) * sx, dy = ((long)y - Y) * sy, err = dx + dy;
    for (;;) {
        pixel(x, y, c);
        if (x == X && y == Y)
            break;
        long e = 2 * err;
        if (e >= dy) {
            err += dy;
            x += sx;
        }
        if (e <= dx) {
            err += dx;
            y += sy;
        }
    }
}
void bitmap(int x, int y, const unsigned char *mask, int w, int h, color c) {
    box r = clip((box){x, y, w, h});
    for (int j = r.y; j < r.y + r.h; j++)
        for (int i = r.x; i < r.x + r.w; i++) {
            unsigned a = mask[(j - y) * w + i - x];
            if (!a)
                continue;
            color *dst = canvas.pixels + j * canvas.w + i, bg = *dst, result = 0;
            for (int k = 0; k <= 16; k += 8)
                result |= ((((c >> k) & 255) * a + ((bg >> k) & 255) * (255 - a)) / 255) << k;
            *dst = result;
        }
}
static const unsigned char *glyph(enum face f, char c) {
    return faces[f] + ((c >= 32 && c <= 126 ? c : '?') - 32)*(cell_size[f]*cell_size[f]+1);
}
int measure(const char *s, enum face f) {
    int n = 0;
    while (*s)
        n += *glyph(f, *s++);
    return n;
}
static void run(int x, int y, const char *s, size_t n, enum face f, color c, int width) {
    while (n-- && width > 0 && x < canvas.w) {
        const unsigned char *g = glyph(f, *s++);
        int w = cell_size[f];
        if (width >= w)
            bitmap(x, y, g+1, w, w, c);
        else
            for (int j=0;j<w;j++)
                bitmap(x, y+j, g+1+j*w, width, 1, c);
        x += *g;
        width -= *g;
    }
}
void label(int x, int y, const char *s, enum face f, color c) {
    run(x,y,s,strlen(s),f,c,INT32_MAX);
}
void caption(int x, int y, int width, const char *s, enum face f, color c) {
    if (measure(s,f) <= width) {
        run(x,y,s,strlen(s),f,c,width);
        return;
    }
    int used = 0, room = width-measure("...",f);
    size_t n = 0;
    while (s[n] && used+*glyph(f,s[n]) <= room)
        used += *glyph(f,s[n++]);
    run(x,y,s,n,f,c,used);
    run(x+used,y,"...",3,f,c,width-used);
}
// Break long words when needed. The last visible line indicates overflow.
int paragraph(box b, const char *s, enum face f, color c) {
    int lines = 0;
    while (*s && b.h >= cell_size[f] && b.w > 0) {
        size_t n = 0, gap = 0;
        int used = 0;
        while (s[n] && s[n]!='\n' && used+*glyph(f,s[n]) <= b.w) {
            if (s[n]==' ') gap=n;
            used += *glyph(f,s[n++]);
        }
        if (s[n] && s[n]!='\n' && b.h-leading[f] < cell_size[f]) {
            caption(b.x,b.y,b.w,s,f,c);
            return lines+1;
        }
        if (s[n] && s[n]!=' ' && s[n]!='\n' && gap) n=gap;
        if (!n && *s!='\n') break;
        run(b.x,b.y,s,n,f,c,b.w);
        s += n;
        if (*s=='\n') s++;
        while (*s==' ') s++;
        b.y += leading[f];
        b.h -= leading[f];
        lines++;
    }
    return lines;
}
// Keep the tip on the hit-tested pixel. Turn the body inward at the edges.
box cursor_bounds(int x, int y) {
    return clip((box){x > canvas.w - CURSOR_W ? x + 1 - CURSOR_W : x,
                      y > canvas.h - CURSOR_H ? y + 1 - CURSOR_H : y, CURSOR_W, CURSOR_H});
}
void cursor(int x, int y) {
    box b = cursor_bounds(x, y);
    int sx = b.x < x ? -1 : 1, sy = b.y < y ? -1 : 1;
    pixel(x, y, 0x7affed);
    for (int j = 1; j < CURSOR_H; j++)
        for (int i = 0; i <= j * 2 / 3; i++)
            if (j < 13 || i < 5)
                pixel(x + sx * i, y + sy * j,
                      i && i < j * 2 / 3 && j != 12 && j < 17 ? 0xffffff : 0x07101f);
}

// The operational grid uses a fixed design size. Expand backwards in
// the existing backbuffer to avoid allocating a second full HD surface.
static box workspace_bounds(void) {
    int w=canvas.w, h=w*9/16;
    if (h>canvas.h) { h=canvas.h; w=h*16/9; }
    return (box){(canvas.w-w)/2,(canvas.h-h)/2,w,h};
}
void workspace_pointer(struct event *e) {
    if (e->type!=POINTER || canvas.w<1280 || canvas.h<720) return;
    box b=workspace_bounds();
    int x=(int)e->x-b.x,y=(int)e->y-b.y;
    e->x=x<0 ? 0:x>=b.w ? 1279:x*1280/b.w;
    e->y=y<0 ? 0:y>=b.h ? 719:y*720/b.h;
}
void fit_workspace(void) {
    if ((canvas.w==1280 && canvas.h==720) || canvas.w<1280 || canvas.h<720) return;
    box b=workspace_bounds();
    static int index[2048];
    if (canvas.w>2048) return;
    for (int i=0;i<b.w;i++) index[i]=i*1280/b.w;
    for (int y=b.h-1;y>=0;y--) {
        color *dst=canvas.pixels+(y+b.y)*canvas.w+b.x;
        color *src=canvas.pixels+y*720/b.h*canvas.w;
        for (int x=b.w-1;x>=0;x--) dst[x]=src[index[x]];
    }
    fill((box){0,0,b.x,canvas.h},0x080e19);
    fill((box){b.x+b.w,0,canvas.w-b.w-b.x,canvas.h},0x080e19);
    fill((box){0,0,canvas.w,b.y},0x080e19);
    fill((box){0,b.y+b.h,canvas.w,canvas.h-b.y-b.h},0x080e19);
}
