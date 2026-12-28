#include "ports.h"
#include "task.h"
#include <string.h>

u64 boot_epoch, jitter[16];
static bool seeded;

// fw_cfg is accessible to the trusted host and kernel only. Copy just
// the selected node bundle, never expose a general firmware file API.
static void read_bytes(void *dst, unsigned n) {
    for (unsigned i = 0; i < n; i++)
        ((u8 *)dst)[i] = inb(0x511);
}
static long firmware(const char *name, void *dst, unsigned limit) {
    outw(0x510, 0x19);
    u32 count;
    read_bytes(&count, 4);
    count = __builtin_bswap32(count);
    if (count > 1024)
        return IO_ERROR;
    while (count--) {
        struct { u32 len; u16 selector, reserved; char name[56]; } file;
        read_bytes(&file, sizeof(file));
        if (strncmp(name, file.name, sizeof(file.name)))
            continue;
        unsigned len = __builtin_bswap32(file.len);
        if (!len || len > limit)
            return FULL;
        outw(0x510, __builtin_bswap16(file.selector));
        read_bytes(dst, len);
        return len;
    }
    return MISSING;
}
static void wipe(volatile u8 *p, unsigned n) {
    while (n--)
        *p++ = 0;
}
static bool seed(u8 *bytes) {
    if (seeded || firmware("opt/mallos/seed", bytes, 48) != 48)
        return false;
    u32 a, b, c, d;
    __asm__ volatile("cpuid" : "=a"(a),"=b"(b),"=c"(c),"=d"(d) : "a"(1));
    if (!(c & (1u<<30)))
        return false;
    for (unsigned i = 0; i < 4; i++) {
        u64 word;
        bool ok;
        for (int j = 0; j < 10; j++) {
            __asm__ volatile("rdrand %0" : "=r"(word), "=@ccc"(ok));
            if (ok)
                break;
        }
        if (!ok)
            return false;
        memcpy(bytes+48+i*8, &word, 8);
    }
    memcpy(bytes+80, jitter, sizeof(jitter));
    return true;
}
long platform_call(struct frame *f) {
    static u8 buffer[32768];
    if (f->rax == DISPLAY_PROFILE) {
        u8 mode;
        if (firmware("opt/mallos/display",&mode,1)==1 && mode>='0' && mode<='2')
            return mode-'0';
        return 1;
    }
    if (f->rax == WALL_TIME)
        return boot_epoch >= 1704067200 && boot_epoch < 4102444800ULL ?
            (long)(boot_epoch + ticks/HZ) : IO_ERROR;
    long rc;
    if (f->rax == SEED) {
        if (f->rsi != 80+sizeof(jitter))
            return INVALID;
        rc = seed(buffer) ? (long)f->rsi : IO_ERROR;
    } else {
        if (!f->rsi || f->rsi > sizeof(buffer))
            return INVALID;
        rc = firmware(f->rax == DEVICE_KEY ? "opt/mallos/gateway" :
                      f->rax == MALL_CONFIG ? "opt/mallos/mall" :
                      f->rax == TEST_INPUT ? "opt/mallos/check" :
                      f->rax == BOOTSTRAP ? "opt/mallos/accounts" : "opt/mallos/node",
                      buffer, f->rsi);
    }
    if (rc > 0 && !store_user(current->owner, f->rdi, buffer, rc))
        rc = BAD_ADDRESS;
    if (rc > 0 && f->rax == SEED)
        seeded = true;
    wipe(buffer, sizeof(buffer));
    return rc;
}
