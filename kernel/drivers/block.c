#include "pci.h"
#include "device.h"
#include "task.h"

// Q35 root bus, transitional virtio PCI I/O BAR. One outstanding chain.
// DMA uses pinned kernel storage, never caller memory (even on timeout).
static u16 port;
static unsigned size, used;
static _Alignas(4096) union {
    struct desc table[256];
    u16 words[6144];
} ring;
static volatile u16 *avail, *done;
static _Alignas(4096) struct {
    u32 type, reserved;
    u64 lba;
    u8 bytes[512];
    volatile u8 status;
} req;

static bool start(struct device *d) {
    outb(port + 18, 0);
    if (inb(port + 18))
        return false;
    outb(port + 18, 3);
    u32 features = inl(port);
    if ((features & 32) || !(features & 512))
        return false;
    outl(port + 4, 512); // FLUSH
    outw(port + 14, 0);
    size = inw(port + 12);
    if (size < 4 || size > 256 || inl(port + 8))
        return false;
    avail = ring.words + size * sizeof(struct desc) / sizeof(u16);
    done = (void *)(((u64)(avail + 3 + size) + 4095) & ~4095ULL);
    avail[0] = 1;
    outl(port + 8, dma(&ring) >> 12);
    d->units = inl(port + 20) | ((u64)inl(port + 24) << 32);
    outb(port + 18, 7);
    return d->units && inb(port + 18) == 7;
}

static long request(unsigned type, u64 lba, void *buf, size_t n) {
    if (disk.status != ONLINE)
        return IO_ERROR;
    if (type != 4 && (n != 512 || !buf || lba >= disk.units))
        return INVALID;
    req.type = type;
    req.lba = lba;
    req.status = 255;
    if (type == 1)
        memcpy(req.bytes, buf, 512);
    u64 base = dma(&req);
    ring.table[0] = (struct desc){base, 16, 1, type == 4 ? 2 : 1};
    ring.table[1] = (struct desc){base + 16, 512, type ? 1 : 3, 2};
    ring.table[2] = (struct desc){base + 528, 1, 2, 0};
    avail[2 + used % size] = 0;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    avail[1] = used + 1;
    outw(port + 16, 0);
    u64 begin = __builtin_readcyclecounter();
    while (done[1] == (u16)used) {
        // A descheduled QEMU I/O thread can stall for over a billion
        // TSC cycles during simultaneous flushes. Keep a finite budget,
        // and recheck completion after the time read before resetting.
        if (__builtin_readcyclecounter() - begin > 12000000000ULL && done[1] == (u16)used) {
            log_start("ERROR", "VirtIO block timeout lba=");
            serial_number(lba);
            serial_write(" type=");
            serial_number(type);
            serial_write("\n");
            goto fail;
        }
        __asm__ volatile("pause");
    }
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if (done[1] != (u16)(used + 1) || done[2 + 4 * (used % size)] || done[3 + 4 * (used % size)])
        goto fail;
    used++;
    inb(port + 19);
    if (req.status) {
        log_start("WARN", "VirtIO block status=");
        serial_number(req.status);
        serial_write(" lba=");
        serial_number(lba);
        serial_write("\n");
        return IO_ERROR;
    }
    if (!type)
        memcpy(buf, req.bytes, 512);
    return n;
fail:
    disk.status = FAILED;
    outb(port + 18, 0);
    return IO_ERROR;
}
static long read_sector(u64 unit, void *buf, size_t n) {
    return request(0, unit, buf, n);
}
static long write_sector(u64 unit, void *buf, size_t n) {
    return request(1, unit, buf, n);
}
static long flush(unsigned op) {
    return op ? INVALID : request(4, 0, NULL, 0);
}
struct device disk = {.name = "vda",
                      .kind = BLOCK,
                      .init = start,
                      .read = read_sector,
                      .write = write_sector,
                      .control = flush};

void disk_init(void) {
    for (unsigned fn = 0; fn < 256; fn++) {
        if (pci(fn, 0) != 0x10011af4)
            continue;
        u32 bar = pci(fn, 16);
        if (!(bar & 1) || bar < 5 || bar > 0xffe1)
            continue;
        port = bar & ~3;
        if (inl(port) & 32)
            continue;
        // Limit writes to the explicitly assigned QEMU data slot.
        if (fn != 5 * 8)
            continue;
        u16 command = pci(fn, 4);
        outw(0xcfc, command | 5);
        if (!attach(&disk)) {
            outb(port + 18, 0);
            return;
        }
        log_start("BLOCK", "sectors=");
        serial_number(disk.units);
        serial_write("\n");
        if (probe_mode) {
            u8 sector[512];
            KASSERT(disk.units >= 3 && transfer(&disk, false, disk.units - 1, sector, 512) == 512);
            for (int i = 0; i < 512; i++)
                KASSERT(sector[i] == (u8)i);
            KASSERT(transfer(&disk, true, disk.units, sector, 512) == INVALID &&
                    transfer(&disk, true, UINT64_MAX, sector, 512) == INVALID &&
                    transfer(&disk, true, 0, sector, 511) == INVALID);
            memset(sector, 0x57, 512);
            KASSERT(transfer(&disk, true, disk.units - 2, sector, 512) == 512 && !flush(0));
            memset(sector, 0, 512);
            KASSERT(transfer(&disk, false, disk.units - 2, sector, 512) == 512);
            for (int i = 0; i < 512; i++)
                KASSERT(sector[i] == 0x57);
            log_start("PASS", "Block IO bounds and readback\n");
        }
        return;
    }
    log_start("INFO", "No writable virtio data disk\n");
}
