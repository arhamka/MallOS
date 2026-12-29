// All counters come from the live Core process, authenticated gateway
// or kernel snapshots. Only aggregate information reaches this console.
static void stat_line(unsigned column,unsigned row,const char *title,unsigned long n) {
    int x=35+column*308,y=172+row*32;
    char value[21];
    char *end=value+20;
    *end=0;
    do {
        *--end='0'+n%10;
        n/=10;
    } while (n);
    if (!(row%2)) rounded((box){x+6,y-3,282,26},6,CARD,CARD,CARD,256);
    label(x+10,y,title,SMALL,MUTED);
    label(x+280-measure(end,SMALL),y,end,SMALL,TEXT);
}
static void site_console(const struct runtime_stats *r,const struct capacity *s,
    unsigned enrolled,unsigned secure,unsigned online,unsigned stale,unsigned sessions,
    unsigned subscriptions,unsigned views,unsigned queued,unsigned lag) {
    unsigned count[SPEAKER+1]={0},up[SPEAKER+1]={0},active=0,pending=0,playing=0,lost=0,connected=0,registered=0;
    for (unsigned i=1;i<=place_count;i++) {
        unsigned kind=places[i].kind;
        if (kind<CAMERA) continue;
        const struct state *v=devices+i;
        ++count[kind];
        ++registered;
        up[kind]+=v->health==FRESH;
        connected+=v->health==FRESH;
        lost+=v->health==DISCONNECTED;
        active+=v->stage==RAISED || v->stage==ASSIGNED;
        pending+=v->outcome==PENDING;
        playing+=kind==SPEAKER && v->health==FRESH && v->bits;
    }
    static unsigned previous;
    static long sample;
    long time=now();
    unsigned rate=sample && time>sample ? (frames-previous)*500/(time-sample):0;
    previous=frames;
    sample=time;
    const char *const groups[]={"Access and events","Field network","Automation and data","Kernel and network"};
    for (int i=0;i<4;i++) {
        int x=35+i*308;
        panel((box){x,116,294,540},PANEL,EDGE);
        icon((enum symbol[]){I_SHIELD,I_SIGNAL,I_LIGHT,I_PULSE}[i],x+12,129,HIGHLIGHT);
        label(x+43,128,groups[i],BOLD,TEXT);
        line(x+9,159,x+281,159,EDGE);
    }
    stat_line(0,0,"Secure connections",secure);
    stat_line(0,1,"Enrolled stations",enrolled);
    stat_line(0,2,"Online stations",online);
    stat_line(0,3,"Stale stations",stale);
    stat_line(0,4,"Active sessions",sessions);
    stat_line(0,5,"Successful logins",successes);
    stat_line(0,6,"Failed verifications",failures);
    stat_line(0,7,"Event subscriptions",subscriptions);
    stat_line(0,8,"Event sequence",sequence);
    stat_line(0,9,"History used / 256",sequence>HISTORY ? HISTORY:sequence);
    stat_line(0,10,"Max subscriber lag",lag);
    stat_line(0,11,"Queued bytes",queued);
    stat_line(0,12,"Active incidents",active);
    stat_line(0,13,"Audit records",sequence);
    stat_line(0,14,"Journal errors",journal_errors);
    stat_line(1,0,"Registered devices",registered);
    stat_line(1,1,"Connected devices",connected);
    stat_line(1,2,"Offline devices",lost);
    stat_line(1,3,"Meters",count[METER]);
    stat_line(1,4,"Online meters",up[METER]);
    stat_line(1,5,"Lights",count[LIGHT]);
    stat_line(1,6,"Online lights",up[LIGHT]);
    stat_line(1,7,"PA endpoints",count[SPEAKER]);
    stat_line(1,8,"Online PA",up[SPEAKER]);
    stat_line(1,9,"Online cameras",up[CAMERA]);
    stat_line(1,10,"Online doors",up[DOOR]);
    stat_line(1,11,"Camera frames / s",rate);
    stat_line(1,12,"Camera views",views);
    stat_line(1,13,"Reports",reports);
    stat_line(1,14,"Rejected reports",rejected);
    stat_line(2,0,"Pending commands",pending);
    stat_line(2,1,"Confirmed",completed);
    stat_line(2,2,"Failed or unknown",failed_commands);
    stat_line(2,3,"Enabled schedules",running_timers);
    stat_line(2,4,"Dispatched edges",timer_runs);
    stat_line(2,5,"Schedule failures",timer_errors);
    stat_line(2,6,"PA playing",playing);
    stat_line(2,7,"Product records",product_count);
    stat_line(2,8,"Database bytes",sequence*sizeof(struct record));
    stat_line(2,9,"Volume blocks",s->blocks);
    stat_line(2,10,"Free blocks",s->free_blocks);
    stat_line(2,11,"Free inodes",s->free_inodes);
    stat_line(2,12,"Bytes / block",s->block_size);
    stat_line(2,13,"Max commit ms",commit_max*2);
    stat_line(2,14,"Max field poll ms",poll_max*2);
    stat_line(3,0,"Processes / 16",r->processes);
    stat_line(3,1,"Threads / 32",r->threads);
    stat_line(3,2,"Ready threads",r->ready);
    stat_line(3,3,"Context switches",r->switches);
    stat_line(3,4,"Free pages",r->free_pages);
    stat_line(3,5,"Heap bytes",r->heap);
    stat_line(3,6,"Uptime seconds",r->uptime);
    stat_line(3,7,"Frames received",r->rx);
    stat_line(3,8,"Frames sent",r->tx);
    stat_line(3,9,"Network errors",r->errors);
    char levels[24], *at=levels;
    for (int i=0;i<4;i++) {
        if (i) *at++='/';
        at=decimal(at,r->queue[i]);
    }
    label(970,491,"MLFQ ready  0 / 1 / 2 / 3",SMALL,MUTED);
    label(1238-measure(levels,SMALL),491,levels,SMALL,HIGHLIGHT);
    label(970,519,"eth0     10.77.0.1   /   TLS 1.2",SMALL,TEXT);
    label(970,551,r->devices ? "eth1     10.78.0.1":"eth1     offline",SMALL,TEXT);
    status(970,590,gateway_fault ? "Gateway fault":connected ? "Simulation live":"Gateway idle",
           gateway_fault ? WARN:connected ? OK:OFF);
    status(45,677,journal_errors ? "Check journal":"Hash chain verified on replay",journal_errors ? WARN:OK);
    label(783,677,"Isolated simulation     /     No physical equipment",SMALL,MUTED);
    print("Capacity blocks=%u free=%u files_free=%u journal_errors=%u commands=%u failed=%u timers=%u q0=%u q1=%u q2=%u q3=%u",
          s->blocks,s->free_blocks,s->free_inodes,journal_errors,completed,failed_commands,timer_runs,
          r->queue[0],r->queue[1],r->queue[2],r->queue[3]);
    print("Metrics proc=%u threads=%u ready=%u queued=%u lag=%u commit_ms=%u poll_ms=%u online=%u pending=%u",
          r->processes,r->threads,r->ready,queued,lag,commit_max*2,poll_max*2,connected,pending);
}
