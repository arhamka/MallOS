#include "device.h"
#include "task.h"
#include "memory.h"
#include "cpu.h"

struct __attribute__((packed)) descriptor { u16 limit; u64 base; };
struct __attribute__((packed)) gate {
    u16 low, cs;
    u8 ist, attr;
    u16 middle;
    u32 high, reserved;
};
static struct __attribute__((packed)) {
    u32 reserved;
    u64 rsp[3], pad, ist[7], tail;
    u16 zero, iomap;
} tss;
static u64 gdt[7] = {
    0, 0xaf9a000000ffff, 0xcf92000000ffff, 0xcff2000000ffff, 0xaffa000000ffff
};
static struct gate idt[256];
static u8 emergency[4][16384] __attribute__((aligned(16)));
extern u64 stubs[];
extern void tables_load(struct descriptor *, struct descriptor *);
volatile u64 ticks;
u64 vectors[256], hhdm;
static bool probe;

void kernel_stack(u64 top) { tss.rsp[0] = top; }

struct frame *interrupt(struct frame *f) {
    ++vectors[f->vector];
    if (f->vector == 128) return syscall(f);
    if (f->vector == 129) return schedule(f);
    if (f->vector == 14 && fault_probe(f)) return f;
    if (f->vector == 32) {
        jitter[ticks%16] = __builtin_readcyclecounter();
        ++ticks;
        eoi();
        return schedule(f);
    }
    if (f->vector >= 33 && device_irq(f->vector)) {
        eoi();
        return f;
    }
    if (f->vector == 255 || (probe && f->vector == 3))
        return f;
    log_start("FAULT", "vector=");
    serial_number(f->vector);
    serial_write(" error=");
    serial_hex(f->error);
    serial_write(" rip=");
    serial_hex(f->rip);
    serial_write(" cs=");
    serial_hex(f->cs);
    serial_write(" rsp=");
    serial_hex(f->rsp);
    if (f->vector == 14) {
        u64 addr;
        __asm__ volatile("mov %%cr2,%0" : "=r"(addr));
        serial_write(" cr2=");
        serial_hex(addr);
    }
    serial_write("\n");
    if (f->cs == 0x23 && f->vector < 32 && f->vector != 2 &&
        f->vector != 8 && f->vector != 18 && current && current->owner) {
        KASSERT((u64)f+sizeof(*f) == (u64)current->stack+STACK);
        terminate(current->owner,128+f->vector);
        return schedule(f);
    }
    panic("Unexpected CPU exception");
}

void cpu_init(u64 rsdp, u64 offset, u64 delta) {
    hhdm = offset;
    u64 cr4;
    __asm__ volatile("mov %%cr4,%0" : "=r"(cr4));
    KASSERT(!(cr4 & (1 << 12)));
    u64 base = (u64)&tss;
    tss.iomap = sizeof(tss);
    for (int i = 0; i < 4; ++i) tss.ist[i] = (u64)&emergency[i][16384];
    gdt[5] = (sizeof(tss)-1) | ((base & 0xffffff) << 16) |
             (0x89ULL << 40) | ((base & 0xff000000) << 32);
    gdt[6] = base >> 32;
    for (int i = 0; i < 256; ++i) {
        u64 p = stubs[i];
        int ist = i == 8 ? 1 : i == 2 ? 2 : i == 18 ? 3 : i == 3 ? 4 : 0;
        idt[i] = (struct gate){p, 8, ist, i == 128 ? 0xee : 0x8e, p >> 16, p >> 32, 0};
    }
    tables_load(&(struct descriptor){sizeof(gdt)-1,(u64)gdt},
                &(struct descriptor){sizeof(idt)-1,(u64)idt});
    probe = true;
    u64 sentinel;
    __asm__ volatile("int3" : "=a"(sentinel) : "a"(0x12345678UL) : "memory");
    probe = false;
    KASSERT(sentinel == 0x12345678 && vectors[3] == 1);
    route_timer(rsdp, delta);
    while (ticks < 16) __asm__ volatile("sti; hlt; cli" ::: "memory");
    KASSERT(vectors[32] == ticks && !(irq_save() & 512));
    log_start("PASS", "IST breakpoint and periodic IRQ0\n");
}
