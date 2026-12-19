#include "device.h"
#include "cpu.h"

// Limine base revision 3 excludes MMIO and ACPI tables from the direct map.
// Reserve a supervisor window before the general allocator is available.
static u64 tables[3][512] __attribute__((aligned(4096)));
static unsigned used;
static volatile u32 *lapic, *io;

static void *window(u64 pa, unsigned size, bool device) {
    unsigned start = used;
    u64 offset = pa & 4095;
    KASSERT(pa && size && size <= 1<<20 && pa <= UINT64_MAX-size);
    for (unsigned i = 0; i < size + offset; i += 4096) {
        KASSERT(used < 512);
        tables[2][used++] = (pa - offset + i) | (device ? 27 : 1);
    }
    activate(root());
    return (void *)(0xffffff0000000000ULL + start*4096 + offset);
}

static u64 get(const u8 *p, unsigned n) {
    u64 value = 0;
    while (n) value = value*256 + p[--n];
    return value;
}

static void checksum(const u8 *p, unsigned n) {
    u8 sum = 0;
    while (n--) sum += *p++;
    KASSERT(sum == 0);
}

static const u8 *acpi(u64 addr) {
    const u8 *p = window(addr, 36, false);
    u32 n = get(p+4,4);
    KASSERT(n >= 36);
    p = window(addr, n, false);
    checksum(p, n);
    return p;
}

static void out(u16 port, u8 data) {
    __asm__ volatile("outb %0,%1" :: "a"(data), "Nd"(port));
}

static void io_write(unsigned reg, u32 value) {
    io[0] = reg;
    io[4] = value;
}

void eoi(void) { lapic[0xb0/4] = 0; }

static u32 gsi[16],flags[16],last;
void isa_route(unsigned i, unsigned vector) {
    KASSERT(i < 16 && gsi[i] <= last);
    io_write(17 + 2 * gsi[i], lapic[0x20 / 4] & 0xff000000);
    io_write(16 + 2 * gsi[i], vector | ((flags[i] & 10) << 12));
}

void route_timer(u64 rsdp, u64 delta) {
    u64 *pml4 = (void *)(hhdm + root());
    KASSERT(!pml4[510]);
    for (int i = 0; i < 2; ++i)
        tables[i][0] = ((u64)tables[i+1] - delta) | 3;
    pml4[510] = ((u64)tables[0] - delta) | 3;
    const u8 *r = window(rsdp,36,false);
    checksum(r,20);
    unsigned stride = r[15] >= 2 ? 8 : 4;
    if (stride == 8) checksum(r,36);
    const u8 *xsdt = acpi(get(r+(stride == 8 ? 24 : 16),stride));
    const u8 *m = NULL;
    for (unsigned i = 36; i+stride <= get(xsdt+4,4); i += stride) {
        u64 addr = get(xsdt+i,stride);
        if (get(window(addr,4,false),4) == 0x43495041) {
            m = acpi(addr); // APIC
            break;
        }
    }
    KASSERT(m && get(m+4,4) >= 44);
    for(unsigned i=0;i<16;i++)gsi[i]=i;
    lapic = window(get(m+36,4),4096,true);
    for (unsigned i = 44; i < get(m+4,4); ) {
        const u8 *p = m+i;
        KASSERT(i+2 <= get(m+4,4) && p[1] >= 2 && i+p[1] <= get(m+4,4));
        if (*p == 1 && p[1] >= 12 && !get(p+8,4))
            io = window(get(p+4,4),4096,true);
        if (*p == 2 && p[1] >= 10 && !p[2] && p[3]<16) {
            gsi[p[3]] = get(p+4,4);
            flags[p[3]] = get(p+8,2);
        }
        i += p[1];
    }
    KASSERT(io);
    out(0x21,255);
    out(0xa1,255);
    lapic[0xf0/4] = 0x1ff;
    lapic[0x80/4] = 0;
    io[0] = 1;
    last = (io[4] >> 16) & 255;
    for (unsigned i = 0; i <= last; ++i) io_write(16+2*i, 1<<16);
    isa_route(0,32);
    unsigned divisor = 1193182/HZ;
    out(0x43,0x34);
    out(0x40,divisor);
    out(0x40,divisor >> 8);
}
