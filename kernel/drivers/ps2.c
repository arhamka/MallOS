#include "device.h"
#include "ports.h"
#include "task.h"

#define RING 128
static struct event queue[RING];
static unsigned head, count;
u64 dropped;
unsigned input_peak;
static bool held[256], caps, ext, absolute;
static unsigned skip;
static struct device keyboard, mouse;
static unsigned width, height, x, y, phase;
static u8 packet[3];
u64 keys, pointers;
static void motion(u8 data);

static void emit(struct event e) {
    if (count == RING) {
        head = (head + 1) % RING;
        count--;
        dropped++;
    }
    queue[(head + count++) % RING] = e;
    if (count>input_peak) input_peak=count;
}
static long pop(u64 unit, void *out, size_t n) {
    (void)unit;
    if (n != sizeof(struct event))
        return INVALID;
    if (!count)
        return AGAIN;
    memcpy(out, &queue[head], n);
    memset(&queue[head], 0, n);
    head = (head + 1) % RING;
    count--;
    return n;
}
long input(struct frame *f) {
    struct event e;
    if (!store_user(current->owner, f->rdi, NULL, sizeof(e)))
        return BAD_ADDRESS;
    long result = transfer(count && queue[head].type == POINTER ? &mouse : &keyboard, false, 0, &e,
                           sizeof(e));
    if (result > 0)
        KASSERT(store_user(current->owner, f->rdi, &e, sizeof(e)));
    return result;
}

static void scan(u8 raw) {
    static const char plain[] =
        "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'\x60\0\\zxcvbnm,./\0*\0 ";
    static const char shifted[] =
        "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
    if (skip) {
        skip--;
        return;
    }
    if (raw == 0xe1) {
        skip = 5;
        ext = false;
        return;
    }
    if (raw == 0xe0) {
        ext = true;
        return;
    }
    unsigned code = (raw & 127) + (ext ? 128 : 0);
    ext = false;
    if (!code || (code > 58 && code != 156 && code != 157 && code != 184 && code != 200 &&
                  code != 201 && code != 203 && code != 205 && code != 208 && code != 209))
        return;
    bool down = !(raw & 128);
    if (code == 58 && down && !held[code])
        caps = !caps;
    held[code] = down;
    bool shift = held[42] || held[54];
    unsigned mods = shift | ((held[29] || held[157]) ? CTRL : 0) |
                    ((held[56] || held[184]) ? ALT : 0) | (caps ? CAPS : 0);
    unsigned ch = code == 156 ? 10 : code < sizeof(plain) ? plain[code] : 0;
    if (code < sizeof(plain) && (shift ^ (caps && ch >= 'a' && ch <= 'z')))
        ch = shifted[code];
    keys++;
    emit(
        (struct event){.type = KEY, .code = code, .down = down, .mods = mods, .ch = down ? ch : 0});
}

static unsigned clamp(int v, unsigned limit) {
    return v < 0 ? 0 : (unsigned)v < limit ? (unsigned)v : limit - 1;
}
static void motion(u8 data) {
    if (!phase && !(data & 8))
        return;
    packet[phase++] = data;
    if (phase < 3)
        return;
    phase = 0;
    u8 flags = packet[0];
    if (flags & 192)
        return;
    int dx = packet[1] - ((flags & 16) ? 256 : 0), dy = packet[2] - ((flags & 32) ? 256 : 0);
    x = clamp((int)x + dx, width);
    y = clamp((int)y - dy, height);
    pointers++;
    emit((struct event){.type = POINTER, .x = x, .y = y, .buttons = flags & 7});
}

static void read_absolute(void) {
    for (unsigned i=0; i<256; ++i) {
        struct event e;
        int rc = vmmouse_next(&e,width,height);
        if (rc == AGAIN)
            continue;
        if (rc == IO_ERROR) {
            absolute = false;
            phase = 0;
            log_start("WARN","VMMouse stopped, using PS/2\n");
        }
        if (rc <= 0)
            return;
        x = e.x;
        y = e.y;
        pointers++;
        emit(e);
    }
}

static void drain(void) {
    bool notified = false;
    for (int i = 0; i < 64; i++) {
        u8 s = inb(0x64);
        if (!(s & 1))
            break;
        u8 data = inb(0x60);
        if (s & 0xc0) {
            phase = 0;
            ext = false;
            continue;
        }
        if (!(s & 32))
            scan(data);
        else if (absolute)
            notified = true;
        else
            motion(data);
    }
    if (notified)
        read_absolute();
}
static bool send(u16 port, u8 value) {
    for (int i = 0; i < 100000; i++)
        if (!(inb(0x64) & 2)) {
            outb(port, value);
            return true;
        }
    return false;
}
static bool ack(void) {
    for (int i = 0; i < 100000; i++)
        if (inb(0x64) & 1)
            return inb(0x60) == 0xfa;
    return false;
}
static bool setup(struct device *d) {
    if (!send(0x64, 0xad) || !send(0x64, 0xa7))
        return false;
    for (int i = 0; i < 64 && (inb(0x64) & 1); i++)
        inb(0x60);
    if (!send(0x64, 0x60) || !send(0x60, 0x64) || !send(0x60, 0xf4) || !ack())
        return false;
    isa_route(1, d->vector);
    return send(0x64, 0x60) && send(0x60, 0x65);
}
static bool aux_setup(struct device *d) {
    if (!send(0x64, 0xa8) || !send(0x64, 0xd4) || !send(0x60, 0xf6) || !ack() ||
        !send(0x64, 0xd4) || !send(0x60, 0xf4) || !ack())
        return false;
    isa_route(12, d->vector);
    return send(0x64, 0x60) && send(0x60, 0x47);
}
static struct device mouse = {.name = "mouse",
                              .kind = MOUSE,
                              .vector = 44,
                              .units = 1,
                              .irq = drain,
                              .init = aux_setup,
                              .read = pop};
static struct device keyboard = {.name = "kbd",
                                 .kind = KEYBOARD,
                                 .vector = 33,
                                 .units = 1,
                                 .irq = drain,
                                 .init = setup,
                                 .read = pop};
void ps2_init(unsigned w, unsigned h) {
    width = w;
    height = h;
    motion(1);
    motion(200);
    motion(0);
    motion(0);
    KASSERT(!count);
    motion(24);
    motion(255);
    motion(5);
    KASSERT(!x && !y);
    x = w - 1;
    y = h - 1;
    motion(47);
    motion(23);
    motion(255);
    KASSERT(x == w - 1 && y == h - 1 && queue[1].buttons == 7);
    count = 0;
    x = w / 2;
    y = h / 2;
    scan(0xff);
    scan(0);
    KASSERT(!count);
    scan(58);
    scan(186);
    scan(42);
    scan(30);
    KASSERT(queue[3].mods == (SHIFT | CAPS) && queue[3].ch == 'a');
    scan(170);
    scan(30);
    KASSERT(queue[5].ch == 'A');
    for (unsigned i = 0; i < 4096; i++)
        scan(i & 1 ? 158 : 30);
    KASSERT(count == RING && dropped == 4096 + 6 - RING);
    input_peak = count = head = dropped = caps = 0;
    memset(held, 0, sizeof(held));
    keys = pointers = 0;
    if (!attach(&keyboard)) {
        log_start("WARN", "PS2 keyboard unavailable\n");
        return;
    }
    if (!attach(&mouse)) {
        log_start("WARN", "PS2 mouse unavailable\n");
        return;
    }
    absolute = vmmouse_init();
    log_start("INPUT",absolute ? "VMMouse absolute\n" : "PS/2 relative\n");
}
