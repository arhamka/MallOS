#pragma once
#include "ui.h"
#include "metrics.h"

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
static void show_console(unsigned secure, unsigned online, unsigned sessions, unsigned stale,
                         unsigned subscriptions, unsigned views,unsigned queued,unsigned lag) {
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
    fill((box){0,0,canvas.w,canvas.h},CANVAS);
    icon(I_PULSE,46,43,HIGHLIGHT);
    label(80,32,"MallOS",TITLE,HIGHLIGHT);
    label(215,32,"Core Server",TITLE,TEXT);
    status(855,44,stats.online ? "eth0 online" : "Link down",stats.online ? OK : WARN);
    status(1020,44,"Listening on TCP 8443",OK);
    line(44,100,1236,100,EDGE);
    if (extended) {
        site_console(&stats,&space,enrolled,secure,online,stale,sessions,subscriptions,views,queued,lag);
        goto publish;
    }
    label(44,132,"WORKSTATION NETWORK",SMALL,MUTED);
    label(44,163,ip,BOLD,TEXT);
    if (!sealed) {
        label(451,132,"HARDWARE ADDRESS",SMALL,MUTED);
        label(451,163,mac,BOLD,TEXT);
    }
    label(858,132,"TRANSPORT",SMALL,MUTED);
    label(858,163,"Mutual TLS 1.2",BOLD,TEXT);
    const char *sections[] = {"Access","Persistence","Kernel and network"};
    for (int i=0; i<3; i++) {
        int x = 44+i*407;
        panel((box){x,225,378,sealed ? 460:400},PANEL,EDGE);
        label(x+24,247,sections[i],BOLD,HIGHLIGHT);
        line(x+24,292,x+350,292,EDGE);
    }
    metric(44,316,"Secure connections",secure);
    metric(44,358,"Enrolled stations",enrolled);
    metric(44,400,"Online stations",online);
    if (!sealed) {
        metric(44,442,"Stale stations",stale);
        metric(44,484,"Active sessions",sessions);
        metric(44,526,"Successful logins",successes);
        metric(44,568,"Failed verifications",failures);
    } else
        metric(44,442,"Active sessions",sessions);
    metric(451,316,"Event sequence",sequence);
    metric(451,358,"Audit records",sequence);
    metric(451,400,"Database bytes",sequence*sizeof(struct record));
    metric(451,442,"Volume blocks",space.blocks);
    if (!sealed) {
        metric(451,484,"Free blocks",space.free_blocks);
        metric(451,526,"Block bytes",space.block_size);
        metric(451,568,"Free inodes",space.free_inodes);
    }
    metric(858,316,"Frames received",stats.rx);
    metric(858,358,"Frames sent",stats.tx);
    metric(858,400,"Network errors",stats.errors);
    metric(858,442,"Free pages",stats.free_pages);
    if (!sealed) {
        metric(858,484,"Heap bytes",stats.heap);
        metric(858,526,"Context switches",stats.switches);
        metric(858,568,"Uptime (s)",stats.uptime);
        label(44,663,"LOCAL CONSOLE    /    M4",SMALL,MUTED);
    }
    if (sealed) {
        static unsigned previous;
        static long sample;
        unsigned connected=0,registered=0,lost=0,active=0,pending=0;
        for (unsigned i=1;i<=place_count;i++) {
            struct state *s=devices+i;
            registered+=places[i].kind>=CAMERA;
            connected+=s->health==FRESH;
            lost+=s->health==DISCONNECTED;
            active+=s->stage==RAISED || s->stage==ASSIGNED;
            pending+=s->outcome==PENDING;
        }
        long t=now();
        unsigned rate=sample && t>sample ? (frames-previous)*500/(t-sample):0;
        previous=frames;
        sample=t;
        status(451,132,stats.devices ? "eth1   /   10.78.0.1":"eth1 offline",stats.devices ? OK:OFF);
        bool up=field_listener_enabled() && !gateway_fault && connected;
        status(451,164,gateway_fault ? "Storage fault":up ? "Simulator online":"Gateway idle",up ? OK:WARN);
        metric(44,480,"Registered devices",registered);
        metric(44,519,"Connected devices",connected);
        metric(44,558,"Offline devices",lost);
        metric(44,597,"Active incidents",active);
        metric(44,636,"Event subscriptions",subscriptions);
        metric(451,480,"Telemetry received",reports);
        metric(451,519,"Rejected reports",rejected);
        metric(451,558,"Camera frames / s",rate);
        metric(451,597,"Camera views",views);
        metric(451,636,"Free blocks",space.free_blocks);
        metric(858,480,"Pending commands",pending);
        metric(858,519,"Confirmed commands",completed);
        metric(858,558,"Failed or unknown",failed_commands);
        metric(858,597,"Context switches",stats.switches);
        metric(858,636,"Heap bytes",stats.heap);
    }
publish:
    if (extended) fit_workspace();
    present((box){0,0,canvas.w,canvas.h});
    print("Core stats secure=%u enrolled=%u online=%u sessions=%u stale=%u success=%u "
          "failures=%u records=%u rx=%u tx=%u free=%u",secure,enrolled,online,sessions,stale,
          successes,failures,(unsigned)sequence,(unsigned)stats.rx,(unsigned)stats.tx,
          (unsigned)stats.free_pages);
}
