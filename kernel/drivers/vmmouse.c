#include "device.h"

// QEMU's VMPort pointing device uses i8042 mouse packets as notifications.
// The four data words are flags, normalized X and Y, and the wheel delta.
// Keep these commands in Ring 0. The application only receives INPUT events.
enum { VERSION = 10, DATA = 39, STATUS = 40, COMMAND = 41 };
enum { MAGIC = 0x564d5868, READ_ID = 0x45414552, ID = 0x3442554a,
       ABSOLUTE = 0x53424152, DISABLE = 0xf5 };
struct result { u32 a,b,c,d; };

static struct result request(u32 cmd, u32 arg) {
    struct result r = {MAGIC,arg,cmd,0x5658};
    // The device can return values in all six low 32-bit registers.
    __asm__ volatile("inl %%dx, %%eax" : "+a"(r.a), "+b"(r.b), "+c"(r.c), "+d"(r.d)
                     : : "rsi", "rdi", "memory", "cc");
    return r;
}

bool vmmouse_init(void) {
    struct result version = request(VERSION, ~MAGIC);
    if (version.b != MAGIC || version.a == UINT32_MAX)
        return false;
    request(COMMAND,READ_ID);
    // A motion packet may already be queued behind the identification word.
    unsigned pending = request(STATUS,0).a;
    if (pending <= 1024 && pending%4 == 1 && request(DATA,1).a == ID) {
        request(COMMAND,ABSOLUTE);
        if (!(request(STATUS,0).a >> 16))
            return true;
    }
    request(COMMAND,DISABLE);
    return false;
}

// GTK converts pixels using the full framebuffer extent. Round the
// inverse to recover subpixel quantization and clamp the upper endpoint.
static unsigned axis(u32 value, unsigned extent) {
    u64 pixel = ((u64)value*extent+32767)/65535;
    return pixel < extent ? pixel : extent-1;
}

int vmmouse_next(struct event *out, unsigned width, unsigned height) {
    unsigned n = request(STATUS,0).a;
    if (!n)
        return 0;
    if (n > 1024 || n%4) {
        request(COMMAND,DISABLE);
        return IO_ERROR;
    }
    struct result r = request(DATA,4);
    if ((r.a & 0x10000) || r.b > 65535 || r.c > 65535)
        return AGAIN;
    *out = (struct event){.type=POINTER, .code=r.d==1 ? WHEEL_DOWN:r.d==UINT32_MAX ? WHEEL_UP:0,
                          .x=axis(r.b,width), .y=axis(r.c,height),
                          .buttons=((r.a&32)>>5) | ((r.a&16)>>3) | ((r.a&8)>>1)};
    return 1;
}
