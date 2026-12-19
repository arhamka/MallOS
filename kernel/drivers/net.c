#include "pci.h"
#include "net.h"
#include "task.h"

// Transitional PCI, one RX/TX pair, no offloads, ten-byte legacy header.
enum { LIMIT = 256, HDR = 10, FEATURES = (1<<5) | (1<<16) };
struct queue {
    _Alignas(4096) union {
        struct desc table[LIMIT];
        u16 words[6144];
    } ring;
    _Alignas(4096) u8 data[LIMIT][2048];
    volatile u16 *avail, *done;
    bool submitted[LIMIT];
    u16 seen, count;
};
static struct queue rx, tx;
static u16 port;
u8 mac[6];
bool link_up;
u64 net_busy, net_resets;
static u64 oldest;
static unsigned in_flight;

static void submit(struct queue *q, unsigned i) {
    q->submitted[i] = true;
    u16 pos = q->avail[1];
    q->avail[2+pos%q->count] = i;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    q->avail[1] = pos+1;
}
static bool prepare(struct queue *q, unsigned index) {
    memset(q, 0, sizeof(*q));
    outw(port+14, index);
    unsigned n = inw(port+12);
    if (!n || n > LIMIT || (n & (n-1)) || inl(port+8))
        return false;
    q->count = n;
    q->avail = q->ring.words + n*8;
    q->done = (void *)(((u64)(q->avail+3+n)+4095) & ~4095ULL);
    q->avail[0] = 1;
    u64 base = dma(q);
    if (!base || base >> 44 || dma(q->ring.words+2048) != base+4096 ||
        dma(q->ring.words+4096) != base+8192)
        return false;
    for (unsigned i = 0; i < n; i++) {
        u64 addr = dma(q->data[i]);
        if (!addr)
            return false;
        q->ring.table[i] = (struct desc){addr, 2048, index ? 0 : 2, 0};
        if (!index)
            submit(q, i);
    }
    outl(port+8, base >> 12);
    return inl(port+8) == (base >> 12);
}
static bool start(struct device *d) {
    (void)d;
    outb(port+18, 0);
    if (inb(port+18))
        return false;
    outb(port+18, 3);
    if ((inl(port) & FEATURES) != FEATURES)
        return false;
    outl(port+4, FEATURES);
    if (!prepare(&rx, 0) || !prepare(&tx, 1))
        return false;
    unsigned any = 0;
    for (int i = 0; i < 6; i++)
        any |= mac[i] = inb(port+20+i);
    if (!any || (mac[0]&1))
        return false;
    in_flight = 0;
    outb(port+18, 7);
    outw(port+16, 0);
    link_up = inw(port+26)&1;
    return inb(port+18) == 7;
}
struct device nic = {.name="eth0", .kind=NETWORK, .init=start, .units=1};
void net_init(void) {
    unsigned fn = 6*8;
    if (pci(fn, 0) != 0x10001af4)
        return;
    u32 bar = pci(fn, 16);
    if (!(bar&1) || bar < 5 || bar > 0xffe1)
        return;
    port = bar & ~3;
    u16 command = pci(fn, 4);
    outw(0xcfc, command | 5);
    if (!attach(&nic)) {
        outb(port+18, 0);
        return;
    }
    log_start("NET", "virtio mac=");
    for (int i = 0; i < 6; ++i) {
        serial_hex(mac[i]);
        serial_write(i == 5 ? " queues=" : ":");
    }
    serial_number(rx.count);
    serial_write("/");
    serial_number(tx.count);
    serial_write("\n");
}
long net_send(const void *frame, unsigned n) {
    if (!frame || n < 14 || n > MAX_FRAME) {
        nic.errors++;
        return INVALID;
    }
    if (nic.status != ONLINE || !link_up)
        return IO_ERROR;
    unsigned i = 0;
    while (i < tx.count && tx.submitted[i])
        i++;
    if (i == tx.count) {
        net_busy++;
        return AGAIN;
    }
    memset(tx.data[i], 0, HDR+60);
    memcpy(tx.data[i]+HDR, frame, n);
    tx.ring.table[i].len = HDR+(n < 60 ? 60 : n);
    if (!in_flight++)
        oldest = ticks;
    submit(&tx, i);
    outw(port+16, 1);
    return n;
}
static bool drain(struct queue *q, void (*receive)(const u8 *, unsigned)) {
    u16 count = q->done[1] - q->seen;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if (count > q->count)
        return false;
    for (unsigned j = 0; j < count; j++) {
        volatile u16 *p = q->done+2+4*(q->seen%q->count);
        unsigned i = p[0] | ((u32)p[1]<<16), n = p[2] | ((u32)p[3]<<16);
        if (i >= q->count || !q->submitted[i])
            return false;
        q->submitted[i] = false;
        q->seen++;
        if (q == &tx) {
            in_flight--;
            nic.writes++;
            oldest = ticks;
        } else {
            if (n < HDR+14 || n > HDR+MAX_FRAME || q->data[i][0] || q->data[i][1])
                nic.errors++;
            else {
                nic.reads++;
                receive(q->data[i]+HDR, n-HDR);
            }
            submit(q, i);
        }
    }
    if (q == &rx && count)
        outw(port+16, 0);
    return true;
}
void net_poll(void (*receive)(const u8 *, unsigned)) {
    if (nic.status != ONLINE)
        return;
    inb(port+19);
    bool up = inw(port+26)&1;
    if (up != link_up)
        log_start("NET", up ? "link up\n" : "link down\n");
    link_up = up;
    if (inb(port+18) != 7 || !drain(&tx, receive) || !drain(&rx, receive) ||
        (in_flight && ticks-oldest > HZ*3)) {
        nic.errors++;
        net_resets++;
        if (!start(&nic)) {
            outb(port+18, 0);
            link_up = false;
            nic.status = FAILED;
        }
    }
}

static unsigned replies;
static void check_frame(const u8 *p, unsigned n) {
    if (n != 60 || p[12] != 0x88 || p[13] != 0xb5 || p[11] != 3-mac[5])
        return;
    for (unsigned j = 14; j < 60; j++)
        if (p[j] != (u8)(j+p[11]))
            return;
    replies++;
}
void ethernet_test(void) {
    KASSERT(nic.status == ONLINE && link_up);
    u8 frame[60];
    memset(frame, 255, 6);
    memcpy(frame+6, mac, 6);
    frame[12] = 0x88;
    frame[13] = 0xb5;
    for (unsigned i = 14; i < 60; i++)
        frame[i] = i+mac[5];
    KASSERT(net_send(frame, 13) == INVALID && net_send(frame, MAX_FRAME+1) == INVALID);
    for (unsigned i = 0; i < tx.count; i++)
        KASSERT(net_send(frame, 60) == 60);
    KASSERT(net_send(frame, 60) == AGAIN);
    log_start("PASS", "TX backpressure and bounds\n");
    u64 end = ticks + 15*HZ;
    bool reported = false, down = false;
    unsigned before = 0;
    while (ticks < end) {
        net_poll(check_frame);
        if (!link_up) {
            down = true;
            before = replies;
        }
        if (down && link_up && replies > before && nic.errors > 2) {
            log_start("PASS", "RX bounds and link recovery\n");
            down = false;
        }
        if (link_up)
            net_send(frame, 60);
        if (!reported && replies >= 10 && nic.writes >= tx.count) {
            reported = true;
            log_start("PASS", "Ethernet exchange rx=");
            serial_number(replies);
            serial_write(" tx=");
            serial_number(nic.writes);
            serial_write("\n");
        }
        sleep_ticks(5);
    }
    KASSERT(reported);
}
