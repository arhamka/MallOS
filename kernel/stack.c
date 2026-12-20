#include "task.h"
#include "net.h"
#include "lwip/init.h"
#include "lwip/timeouts.h"
#include "lwip/etharp.h"
#include "lwip/inet_chksum.h"
#include "lwip/raw.h"
#include "lwip/udp.h"
#include "lwip/tcp.h"
#include "netif/ethernet.h"
#include <string.h>

static struct netif iface[2];
static ip_addr_t server;
u32 sys_now(void) {
    return ticks * (1000/HZ);
}
static err_t output_frame(struct netif *dev, struct pbuf *p) {

    u8 buf[MAX_FRAME];
    if (p->tot_len > MAX_FRAME || pbuf_copy_partial(p, buf, p->tot_len, 0) != p->tot_len)
        return ERR_BUF;
    long rc = net_send(dev==iface+1,buf, p->tot_len);
    return rc == AGAIN ? ERR_MEM : rc < 0 ? ERR_IF : ERR_OK;
}
static err_t setup(struct netif *dev) {
    dev->name[0] = 'e';
    dev->name[1] = 'n';
    dev->output = etharp_output;
    dev->linkoutput = output_frame;
    dev->mtu = 1500;
    dev->hwaddr_len = 6;
    memcpy(dev->hwaddr, network_mac(dev==iface+1), 6);
    dev->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP | NETIF_FLAG_ETHERNET;
    return ERR_OK;
}
static void input_frame(unsigned index,const u8 *bytes, unsigned len) {
    // lwIP accepts local addresses across interfaces by default. Enforce
    // strong-host input here, including the sender and target of ARP.
    unsigned subnet=77+index;
    bool ip=bytes[12]==8 && bytes[13]==0;
    unsigned src=ip ? 26:28, dst=ip ? 30:38;
    if ((!ip && (bytes[12]!=8 || bytes[13]!=6)) || len<dst+4 ||
        bytes[src]!=10 || bytes[src+1]!=subnet || bytes[src+2] ||
        bytes[dst]!=10 || bytes[dst+1]!=subnet || bytes[dst+2] ||
        bytes[dst+3]!=(index ? 1 : network_mac(0)[5]))
        return;
    struct pbuf *p=pbuf_alloc(PBUF_RAW,len,PBUF_POOL);
    if (!p) {
        network_card(index)->errors++;
        return;
    }
    if (pbuf_take(p,bytes,len)!=ERR_OK || ethernet_input(p,&iface[index])!=ERR_OK)
        pbuf_free(p);
}
static void station_frame(const u8 *p,unsigned n) { input_frame(0,p,n); }
static void device_frame(const u8 *p,unsigned n) { input_frame(1,p,n); }

void stack_start(void) {
    KASSERT(network_card(0)->status==ONLINE && network_mac(0)[5] && network_mac(0)[5]!=255);
    lwip_init();
    IP4_ADDR(&server,10,77,0,1);
    for (unsigned i=0;i<2;i++) {
        if (network_card(i)->status!=ONLINE)
            continue;
        ip4_addr_t ip,mask;
        IP4_ADDR(&ip,10,77+i,0,i ? 1 : network_mac(0)[5]);
        IP4_ADDR(&mask,255,255,255,0);
        KASSERT(netif_add(iface+i,&ip,&mask,IP4_ADDR_ANY,NULL,setup,ethernet_input));
        if (network_up(i))
            netif_set_link_up(iface+i);
        netif_set_up(iface+i);
        log_start("NET",i ? "IPv4 10.78.0." : "IPv4 10.77.0.");
        serial_number(i ? 1:network_mac(0)[5]);
        serial_write("/24\n");
    }
}
void stack_poll(void) {
    u64 flags=irq_save();
    for (unsigned i=0;i<2;i++) {
        if (network_card(i)->status!=ONLINE)
            continue;
        net_poll(i,i ? device_frame:station_frame);
        if (network_up(i))
            netif_set_link_up(iface+i);
        else
            netif_set_link_down(iface+i);
    }
    sys_check_timeouts();
    irq_restore(flags);
}

// Only role=iptest runs this isolated transport exercise.
static bool ping_ok, udp_ok, tcp_ok, closed;
static const char payload[] = "MallOS transport probe";
static u8 ping_reply(void *arg, struct raw_pcb *pcb, struct pbuf *p, const ip_addr_t *addr) {
    (void)arg;
    (void)pcb;
    u8 reply[8];
    if (ip_addr_cmp(&server, addr) && p->tot_len == 28 &&
        pbuf_copy_partial(p, reply, 8, 20) == 8 && !reply[0] && !reply[1] &&
        reply[4] == 42 && reply[6] == 7 && !inet_chksum(reply, sizeof(reply)))
        ping_ok = true;
    return 0;
}
static void datagram(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                     const ip_addr_t *addr, u16 port) {
    (void)arg;
    if (p->tot_len == sizeof(payload) && !pbuf_memcmp(p, 0, payload, sizeof(payload))) {
        udp_ok = true;
        if (network_mac(0)[5] == 1)
            KASSERT(!udp_sendto(pcb, p, addr, port));
    }
    pbuf_free(p);
}
static err_t stream(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    (void)arg;
    KASSERT(err == ERR_OK);
    if (!p) {
        closed = true;
        KASSERT(!tcp_close(pcb));
        return ERR_OK;
    }
    KASSERT(p->tot_len == sizeof(payload) && !pbuf_memcmp(p, 0, payload, sizeof(payload)));
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);
    tcp_ok = true;
    if (network_mac(0)[5] == 1)
        KASSERT(!tcp_write(pcb, payload, sizeof(payload), TCP_WRITE_FLAG_COPY));
    else
        KASSERT(!tcp_shutdown(pcb, 0, 1));
    return ERR_OK;
}
static err_t connected(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    KASSERT(!err && pcb);
    tcp_recv(pcb, stream);
    if (network_mac(0)[5] != 1)
        KASSERT(!tcp_write(pcb, payload, sizeof(payload), TCP_WRITE_FLAG_COPY));
    return ERR_OK;
}
void stack_test(void) {
    stack_start();
    struct udp_pcb *udp = udp_new();
    struct tcp_pcb *tcp = tcp_new();
    struct raw_pcb *icmp = raw_new(1);
    KASSERT(udp && tcp && icmp && !udp_bind(udp, IP_ADDR_ANY, 7777));
    udp_recv(udp, datagram, NULL);
    raw_recv(icmp, ping_reply, NULL);
    bool host = network_mac(0)[5] == 1, started = false;
    if (host) {
        KASSERT(!tcp_bind(tcp, IP_ADDR_ANY, 7778));
        tcp = tcp_listen(tcp);
        KASSERT(tcp);
        tcp_accept(tcp, connected);
    }
    u64 deadline = ticks + 22*HZ, next = 0;
    while (ticks < deadline) {
        stack_poll();
        if (!host && ticks >= next && !started) {
            next = ticks + HZ/4;
            u8 ping[8] = {8, 0, 0, 0, 42, 0, 7, 0};
            u16 check = inet_chksum(ping, 8);
            memcpy(ping+2, &check, 2);
            struct pbuf *p = pbuf_alloc(PBUF_IP, 8, PBUF_RAM);
            KASSERT(p && !pbuf_take(p, ping, 8) && !raw_sendto(icmp, p, &server));
            pbuf_free(p);
            p = pbuf_alloc(PBUF_TRANSPORT, sizeof(payload), PBUF_RAM);
            KASSERT(p && !pbuf_take(p, payload, sizeof(payload)) && !udp_sendto(udp, p, &server, 7777));
            pbuf_free(p);
            if (ping_ok && udp_ok) {
                log_start("PASS", "ICMP and UDP round trips\n");
                KASSERT(!tcp_connect(tcp, &server, 7778, connected));
                started = true;
            }
        }
        if (tcp_ok && closed && udp_ok) {
            log_start("PASS", "TCP payload and FIN\n");
            return;
        }
        sleep_ticks(1);
    }
    panic("transport probe timeout");
}
