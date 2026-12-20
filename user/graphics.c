#include "graphics.h"
struct surface canvas;
static unsigned char atlas[4][95][1601];

void graphics(void) {
    long size = call(SCREEN, 0, 0);
    CHECK(size > 0);
    canvas = (struct surface){(color *)0x10000000, (unsigned)size, size >> 32};
    for (int i = 0; i < canvas.w * canvas.h * 4; i += 4096)
        CHECK(call(GROW, 4096, 0) == 0x10000000 + i);
    CHECK(load_file("/boot/assets/atlas", atlas, sizeof(atlas)) == sizeof(atlas));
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
static unsigned char *glyph(enum face font, char c) {
    return atlas[font][(c >= 32 && c <= 126 ? c : '?') - 32];
}
int measure(const char *s, enum face font) {
    int n = 0;
    while (*s)
        n += glyph(font, *s++)[0];
    return n;
}
void label(int x, int y, const char *s, enum face font, color c) {
    while (*s) {
        const unsigned char *g = glyph(font, *s++);
        bitmap(x, y, g + 1, 40, 40, c);
        x += *g;
    }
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
