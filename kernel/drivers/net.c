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
struct adapter {
    struct device device;
    struct queue rx,tx;
    u16 port;
    u8 address[6];
    bool carrier;
    u64 oldest;
    unsigned in_flight;
};
u64 net_busy, net_resets;
static bool start(struct device *);
static struct adapter cards[2];
struct device *network_card(unsigned index) { return &cards[index].device; }
const u8 *network_mac(unsigned index) { return cards[index].address; }
bool network_up(unsigned index) { return cards[index].carrier; }

static void submit(struct queue *q, unsigned i) {
    q->submitted[i] = true;
    u16 pos = q->avail[1];
    q->avail[2+pos%q->count] = i;
    __atomic_thread_fence(__ATOMIC_RELEASE);
    q->avail[1] = pos+1;
}
static bool prepare(struct adapter *a, struct queue *q, unsigned index) {
    memset(q, 0, sizeof(*q));
    outw(a->port+14, index);
    unsigned n = inw(a->port+12);
    if (!n || n > LIMIT || (n & (n-1)) || inl(a->port+8))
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
    outl(a->port+8, base >> 12);
    return inl(a->port+8) == (base >> 12);
}
static bool start(struct device *d) {
    struct adapter *a=(struct adapter *)d;
    outb(a->port+18, 0);
    if (inb(a->port+18))
        return false;
    outb(a->port+18, 3);
    if ((inl(a->port) & FEATURES) != FEATURES)
        return false;
    outl(a->port+4, FEATURES);
    if (!prepare(a,&a->rx, 0) || !prepare(a,&a->tx, 1))
        return false;
    unsigned any = 0;
    for (int i = 0; i < 6; i++)
        any |= a->address[i] = inb(a->port+20+i);
    if (!any || (a->address[0]&1))
        return false;
    a->in_flight = 0;
    outb(a->port+18, 7);
    outw(a->port+16, 0);
    a->carrier = inw(a->port+26)&1;
    return inb(a->port+18) == 7;
}
static void discover(unsigned index) {
    struct adapter *a=cards+index;
    a->device=(struct device){.name=index ? "eth1":"eth0",.kind=NETWORK,.init=start,.units=1};
    unsigned fn=(6+index)*8;
    if (pci(fn, 0) != 0x10001af4)
        return;
    u32 bar = pci(fn, 16);
    if (!(bar&1) || bar < 5 || bar > 0xffe1)
        return;
    a->port = bar & ~3;
    u16 command = pci(fn, 4);
    outw(0xcfc, command | 5);
    if (!attach(&a->device)) {
        outb(a->port+18, 0);
        return;
    }
    log_start("NET", "virtio mac=");
    for (int i = 0; i < 6; ++i) {
        serial_hex(a->address[i]);
        serial_write(i == 5 ? " queues=" : ":");
    }
    serial_number(a->rx.count);
    serial_write("/");
    serial_number(a->tx.count);
    serial_write("\n");
}
void net_init(void) {
    discover(0);
    if (cards[0].address[5]==1)
        discover(1);
}
long net_send(unsigned index, const void *frame, unsigned n) {
    struct adapter *a=cards+index;
    if (!frame || n < 14 || n > MAX_FRAME) {
        a->device.errors++;
        return INVALID;
    }
    if (a->device.status != ONLINE || !a->carrier)
        return IO_ERROR;
    unsigned i = 0;
    while (i < a->tx.count && a->tx.submitted[i])
        i++;
    if (i == a->tx.count) {
        net_busy++;
        return AGAIN;
    }
    memset(a->tx.data[i], 0, HDR+60);
    memcpy(a->tx.data[i]+HDR, frame, n);
    a->tx.ring.table[i].len = HDR+(n < 60 ? 60 : n);
    if (!a->in_flight++)
        a->oldest = ticks;
    submit(&a->tx, i);
    outw(a->port+16, 1);
    return n;
}
static bool drain(struct adapter *a, struct queue *q, void (*receive)(const u8 *, unsigned)) {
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
        if (q == &a->tx) {
            a->in_flight--;
            a->device.writes++;
            a->oldest = ticks;
        } else {
            if (n < HDR+14 || n > HDR+MAX_FRAME || q->data[i][0] || q->data[i][1])
                a->device.errors++;
            else {
                a->device.reads++;
                receive(q->data[i]+HDR, n-HDR);
            }
            submit(q, i);
        }
    }
    if (q == &a->rx && count)
        outw(a->port+16, 0);
    return true;
}
void net_poll(unsigned index, void (*receive)(const u8 *, unsigned)) {
    struct adapter *a=cards+index;
    if (a->device.status != ONLINE)
        return;
    inb(a->port+19);
    bool up = inw(a->port+26)&1;
    if (up != a->carrier)
        log_start("NET", up ? "link up\n" : "link down\n");
    a->carrier = up;
    if (inb(a->port+18) != 7 || !drain(a,&a->tx, receive) || !drain(a,&a->rx, receive) ||
        (a->in_flight && ticks-a->oldest > HZ*3)) {
        a->device.errors++;
        net_resets++;
        if (!start(&a->device)) {
            outb(a->port+18, 0);
            a->carrier = false;
            a->device.status = FAILED;
        }
    }
}

static unsigned replies;
static void check_frame(const u8 *p, unsigned n) {
    if (n != 60 || p[12] != 0x88 || p[13] != 0xb5 || p[11] != 3-network_mac(0)[5])
        return;
    for (unsigned j = 14; j < 60; j++)
        if (p[j] != (u8)(j+p[11]))
            return;
    replies++;
}
void ethernet_test(void) {
    KASSERT(network_card(0)->status == ONLINE && network_up(0));
    u8 frame[60];
    memset(frame, 255, 6);
    memcpy(frame+6, network_mac(0), 6);
    frame[12] = 0x88;
    frame[13] = 0xb5;
    for (unsigned i = 14; i < 60; i++)
        frame[i] = i+network_mac(0)[5];
    KASSERT(net_send(0,frame, 13) == INVALID && net_send(0,frame, MAX_FRAME+1) == INVALID);
    for (unsigned i = 0; i < cards[0].tx.count; i++)
        KASSERT(net_send(0,frame, 60) == 60);
    KASSERT(net_send(0,frame, 60) == AGAIN);
    log_start("PASS", "TX backpressure and bounds\n");
    u64 end = ticks + 15*HZ;
    bool reported = false, down = false;
    unsigned before = 0;
    while (ticks < end) {
        net_poll(0,check_frame);
        if (!network_up(0)) {
            down = true;
            before = replies;
        }
        if (down && network_up(0) && replies > before && network_card(0)->errors > 2) {
            log_start("PASS", "RX bounds and link recovery\n");
            down = false;
        }
        if (network_up(0))
            net_send(0,frame, 60);
        if (!reported && replies >= 10 && network_card(0)->writes >= cards[0].tx.count) {
            reported = true;
            log_start("PASS", "Ethernet exchange rx=");
            serial_number(replies);
            serial_write(" tx=");
            serial_number(network_card(0)->writes);
            serial_write("\n");
        }
        sleep_ticks(5);
    }
    KASSERT(reported);
}
