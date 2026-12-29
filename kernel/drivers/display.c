#include "device.h"
#include "wordmark.h"
u64 screen_width,screen_height,screen_bytes,updates;
#include "task.h"
#include <limine.h>
#include "console.h"

enum {
    NAVY = 0x141416, BORDER = 0x454548, TEXT = 0xf5f5f7,
    MUTED = 0xb4b4bb, SILVER = 0xd6d6df, RED = 0xef4444
};

// Five columns per glyph, with bit zero at the top. Lowercase maps to caps.
static const uint8_t font[128][5] = {
    ['A'] = {126, 9, 9, 9, 126},     ['B'] = {127, 73, 73, 73, 54},
    ['C'] = {62, 65, 65, 65, 34},    ['D'] = {127, 65, 65, 34, 28},
    ['E'] = {127, 73, 73, 73, 65},   ['F'] = {127, 9, 9, 9, 1},
    ['G'] = {62, 65, 73, 73, 58},    ['H'] = {127, 8, 8, 8, 127},
    ['I'] = {65, 65, 127, 65, 65},   ['J'] = {32, 64, 65, 63, 1},
    ['K'] = {127, 8, 20, 34, 65},    ['L'] = {127, 64, 64, 64, 64},
    ['M'] = {127, 2, 12, 2, 127},    ['N'] = {127, 4, 8, 16, 127},
    ['O'] = {62, 65, 65, 65, 62},    ['P'] = {127, 9, 9, 9, 6},
    ['Q'] = {62, 65, 81, 33, 94},    ['R'] = {127, 9, 25, 41, 70},
    ['S'] = {38, 73, 73, 73, 50},    ['T'] = {1, 1, 127, 1, 1},
    ['U'] = {63, 64, 64, 64, 63},    ['V'] = {31, 32, 64, 32, 31},
    ['W'] = {63, 64, 48, 64, 63},     ['X'] = {99, 20, 8, 20, 99},
    ['Y'] = {3, 4, 120, 4, 3},       ['Z'] = {97, 81, 73, 69, 67},
    ['0'] = {62, 81, 73, 69, 62},    ['1'] = {0, 66, 127, 64, 0},
    ['2'] = {98, 81, 73, 73, 70},    ['3'] = {34, 65, 73, 73, 54},
    ['4'] = {24, 20, 18, 127, 16},   ['5'] = {39, 69, 69, 69, 57},
    ['6'] = {62, 73, 73, 73, 50},    ['7'] = {1, 113, 9, 5, 3},
    ['8'] = {54, 73, 73, 73, 54},    ['9'] = {38, 73, 73, 73, 62},
    ['_'] = {64, 64, 64, 64, 64},    ['-'] = {8, 8, 8, 8, 8},
    ['.'] = {0, 96, 96, 0, 0},       ['='] = {20, 20, 20, 20, 20},
    ['>'] = {0, 65, 34, 20, 8},      ['<'] = {8, 20, 34, 65, 0},
    ['&'] = {54, 73, 86, 32, 80}
};

static const struct limine_framebuffer *screen;

void display_init(const struct limine_framebuffer *fb) {
    KASSERT(fb && fb->address && fb->width >= 640 && fb->height >= 400);
    KASSERT(fb->memory_model == LIMINE_FRAMEBUFFER_RGB && fb->bpp == 32);
    KASSERT(fb->pitch % 4 == 0 && fb->width <= fb->pitch / 4);
    KASSERT(fb->height <= UINT64_MAX / fb->pitch);
    KASSERT(fb->red_mask_size == 8 && fb->green_mask_size == 8 && fb->blue_mask_size == 8);
    KASSERT(fb->red_mask_shift <= 24 && fb->green_mask_shift <= 24 && fb->blue_mask_shift <= 24);
    screen = fb;
    screen_width=fb->width;screen_height=fb->height;screen_bytes=fb->height*fb->pitch;
}

static void rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint32_t rgb) {
    uint32_t pixel = ((rgb >> 16) << screen->red_mask_shift)
                   | (((rgb >> 8) & 255) << screen->green_mask_shift)
                   | ((rgb & 255) << screen->blue_mask_shift);
    volatile uint32_t *base = screen->address;
    for (uint64_t j = y; j < y + h && j < screen->height; ++j) {
        volatile uint32_t *row = base + j * (screen->pitch / 4);
        for (uint64_t i = x; i < x + w && i < screen->width; ++i) row[i] = pixel;
    }
}

static uint64_t text(uint64_t x, uint64_t y, const char *s, unsigned scale, uint32_t color) {
    while (*s) {
        unsigned ch = (unsigned char)*s++;
        if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
        if (ch >= 128) continue;
        for (unsigned col = 0; col < 5; ++col) {
            for (unsigned row = 0; row < 7; ++row) {
                if (font[ch][col] & (1u << row))
                    rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
        x += 6 * scale;
    }
    return x;
}

static uint64_t number(uint64_t x, uint64_t y, uint64_t value) {
    char buf[21];
    char *p = buf + sizeof(buf);
    *--p = 0;
    do {
        *--p = '0' + value % 10;
        value /= 10;
    } while (value);
    return text(x, y, p, 2, TEXT);
}

void display_stage(const char *message, u64 tick) {
    if (!screen) return;
    u64 x=(screen->width-536)/2, y=(screen->height-246)/2+232;
    if (message) {
        rect(x,y,536,16,NAVY);
        text(x+30,y,message,2,SILVER);
    }
    // An indeterminate scanner. Position follows actual scheduler time.
    rect(x,y-24,536,3,BORDER);
    u64 p=(tick*2)%920;
    rect(x+(p>460 ? 920-p:p),y-24,76,3,0x60afff);
}

void display_boot(const char *role, uint64_t usable_mib) {
    u64 x=(screen->width-536)/2, y=(screen->height-246)/2;
    rect(0,0,screen->width,screen->height,NAVY);
    for (u64 i=0;i<y;i++) {
        unsigned k=(y-i)*256/y;
        rect(0,i,screen->width,1,NAVY+(k*12/256<<16)+(k*12/256<<8)+k*14/256);
    }
    for (unsigned i=0;i<72;i++) {
        unsigned fold=i<36 ? i:71-i;
        rect(x+110+i,y+fold*2/3,1,15,i<36 ? 0xc2bfd8:SILVER);
        if (fold<15)
            rect(x+110+i,y+15+fold*2/3,1,41-fold,i<36 ? 0x898997:0x666378);
    }
    u64 pen=x+202;
    for (unsigned g=0;g<6;g++) {
        unsigned fg=g<4 ? TEXT:0xc2bfd8;
        for (unsigned j=0;j<40;j++)
            for (unsigned i=0;i<40;i++) {
                unsigned a=wordmark[g][1+40*j+i],c=0;
                if (!a) continue;
                for (int k=0;k<=16;k+=8)
                    c|=((((fg>>k)&255)*a+((NAVY>>k)&255)*(255-a))/255)<<k;
                rect(pen+2*i,y+2*j-10,2,2,c);
            }
        pen+=2*wordmark[g][0];
    }
    text(x,y+94,"Node role",2,MUTED);
    text(x+232,y+94,role,2,TEXT);
    text(x,y+130,"Usable memory",2,MUTED);
    u64 end=number(x+232,y+130,usable_mib);
    text(end,y+130," MiB",2,TEXT);
    text(x,y+166,"Framebuffer",2,MUTED);
    end=number(x+232,y+166,screen->width);
    text(end,y+166," x ",2,MUTED);
    number(end+36,y+166,screen->height);
    display_stage("CPU AND MEMORY",0);
}

void display_panic(const char *reason) {
    if (!screen) return;
    rect(0, 0, screen->width, screen->height, NAVY);
    text(32, 40, "MallOS kernel panic", 4, RED);
    uint64_t x = 32, y = 100;
    while (*reason) {
        if (x + 12 > screen->width - 32) {
            x = 32;
            y += 22;
        }
        char ch[] = {*reason++, 0};
        x = text(x, y, ch, 2, TEXT);
    }
    text(32, y + 44, "CPU halted", 2, MUTED);
}

void display_core(u64 ticks, u64 switches, u64 pages, u64 calls, u64 faults, u64 queued) {
    if (screen->height < 540) return;
    const char *labels[] = {"Ticks", "Switches", "Free pages", "Syscalls", "Faults", "Ready"};
    u64 values[] = {ticks,switches,pages,calls,faults,queued};
    u64 x = (screen->width-536)/2, y = (screen->height-246)/2+280;
    rect(x,y,536,92,NAVY);
    rect(x,y,536,2,BORDER);
    for (int i = 0; i < 6; ++i) {
        u64 left = x+(i%2)*280, top = y+18+(i/2)*26;
        text(left,top,labels[i],2,MUTED);
        number(left+144,top,values[i]);
    }
}

// A display client owns its linear RGB buffer at the start of GROW.
// Validate the entire geometry against allocated pages before painting.
long video_call(struct frame *f) {
    static u32 row[2048];
    if (screen->width > 2048 || screen->height > 1536)
        return INVALID;
    if (f->rax == SCREEN)
        return (screen->height << 32) | screen->width;
    struct area a;
    struct process *p = current->owner;
    if (!copy_user(p, &a, f->rdi, sizeof(a)))
        return BAD_ADDRESS;
    if (a.x < 0 || a.y < 0 || a.w <= 0 || a.h <= 0 || (u64)a.x + a.w > screen->width ||
        (u64)a.y + a.h > screen->height)
        return INVALID;
    u64 base = 0x10000000;
    if (base + screen->width * screen->height * 4 > p->brk)
        return BAD_ADDRESS;
    updates++;
    for (int y = a.y; y < a.y + a.h; y++) {
        if (!copy_user(p, row, base + 4 * (y * screen->width + a.x), 4 * a.w))
            return BAD_ADDRESS;
        volatile u32 *dst = (volatile u32 *)screen->address + y * (screen->pitch / 4) + a.x;
        for (int x = 0; x < a.w; x++) {
            u32 rgb = row[x];
            dst[x] = (((rgb >> 16) & 255) << screen->red_mask_shift) |
                     (((rgb >> 8) & 255) << screen->green_mask_shift) |
                     ((rgb & 255) << screen->blue_mask_shift);
        }
    }
    return 0;
}
