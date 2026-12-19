#pragma once
#include "ui.h"

// Local Core console. The rendering interface accepts aggregates only.
static void metric(int x, int y, const char *caption, unsigned long number) {
    char digits[21];
    char *p = digits+20;
    *p = 0;
    do {
        *--p = '0'+number%10;
        number /= 10;
    } while (number);
    label(x+24,y,caption,BODY,MUTED);
    label(x+350-measure(p,BOLD),y,p,BOLD,TEXT);
}
static void show_console(unsigned secure, unsigned online, unsigned sessions, unsigned stale) {
    struct runtime_stats stats;
    struct capacity space;
    CHECK(!call(RUNTIME_STATS,(long)&stats,0));
    CHECK(!call(CAPACITY,(long)&space,0));
    unsigned enrolled = 0;
    for (unsigned id=2; id<=STATIONS; id++)
        enrolled += stations[id].enabled;
    char mac[] = "00:00:00:00:00:00", ip[20] = "10.77.0.";
    const char *hex = "0123456789ABCDEF";
    for (unsigned i=0; i<6; ++i) {
        mac[3*i] = hex[stats.mac[i]>>4];
        mac[3*i+1] = hex[stats.mac[i]&15];
    }
    decimal(ip+8,stats.ip);
    fill((box){0,0,canvas.w,canvas.h},NAVY);
    label(44,32,"MallOS",TITLE,CYAN);
    label(215,32,"Core Server",TITLE,TEXT);
    status(855,44,stats.online ? "eth0 online" : "Link down",stats.online ? OK : WARN);
    status(1020,44,"Listening on TCP 8443",OK);
    line(44,100,1236,100,EDGE);
    label(44,132,"WORKSTATION NETWORK",SMALL,MUTED);
    label(44,163,ip,BOLD,TEXT);
    label(451,132,"HARDWARE ADDRESS",SMALL,MUTED);
    label(451,163,mac,BOLD,TEXT);
    label(858,132,"TRANSPORT",SMALL,MUTED);
    label(858,163,"Mutual TLS 1.2",BOLD,TEXT);
    const char *sections[] = {"Access","Persistence","Kernel and network"};
    for (int i=0; i<3; i++) {
        int x = 44+i*407;
        panel((box){x,225,378,400},PANEL,EDGE);
        label(x+24,247,sections[i],BOLD,CYAN);
        line(x+24,292,x+350,292,EDGE);
    }
    metric(44,316,"Secure connections",secure);
    metric(44,358,"Enrolled stations",enrolled);
    metric(44,400,"Online stations",online);
    metric(44,442,"Stale stations",stale);
    metric(44,484,"Active sessions",sessions);
    metric(44,526,"Successful logins",successes);
    metric(44,568,"Failed verifications",failures);
    metric(451,316,"Event sequence",sequence);
    metric(451,358,"Audit records",sequence);
    metric(451,400,"Database bytes",sequence*sizeof(struct record));
    metric(451,442,"Volume blocks",space.blocks);
    metric(451,484,"Free blocks",space.free_blocks);
    metric(451,526,"Block bytes",space.block_size);
    metric(451,568,"Free inodes",space.free_inodes);
    metric(858,316,"Frames received",stats.rx);
    metric(858,358,"Frames sent",stats.tx);
    metric(858,400,"Network errors",stats.errors);
    metric(858,442,"Free pages",stats.free_pages);
    metric(858,484,"Heap bytes",stats.heap);
    metric(858,526,"Context switches",stats.switches);
    metric(858,568,"Uptime (s)",stats.uptime);
    label(44,663,"LOCAL CONSOLE    /    M4",SMALL,MUTED);
    present((box){0,0,canvas.w,canvas.h});
    print("Core stats secure=%u enrolled=%u online=%u sessions=%u stale=%u success=%u "
          "failures=%u records=%u rx=%u tx=%u free=%u",secure,enrolled,online,sessions,stale,
          successes,failures,(unsigned)sequence,(unsigned)stats.rx,(unsigned)stats.tx,
          (unsigned)stats.free_pages);
}
