// Draw the same authorized routes in compact and labelled mode.
static void glyph_button(int x,int y,enum symbol id,unsigned action) {
    box b={x,y,38,38};
    bool hot=clickable(b,action,false);
    rounded(b,12,hot ? GLASS:CARD,hot ? GLASS:CARD,hot ? HIGHLIGHT:EDGE,256);
    icon(id,x+9,y+9,hot ? HIGHLIGHT:TEXT);
}
static void rail(void) {
    int width=compact ? 76:204;
    unsigned progress=ease(rail_start,frame_time,SLIDE_TICKS);
    if (progress<256) width=compact ? 204-progress/2:76+progress/2;
    fill((box){0,0,width,720},PANEL);
    line(width-1,0,width-1,719,blend(PANEL,EDGE,135));
    if (width>160) {
        label(21,22,"MallOS",METRIC,TEXT);
        label(24,86,"WORKSPACE",SMALL,MUTED);
    }
    glyph_button(width-56,19,I_MENU,RAIL);
    unsigned slot=0;
    for (unsigned i=0;i<SCREENS;i++) {
        if (!permitted(i)) continue;
        unsigned j=mall.extended ? slot++:i;
        int y=j<POWER ? 131+55*j:461+44*(j-POWER);
        box b={14,y,width-28,40};
        bool hot=clickable(b,i,!mall.ready),active=screen==i;
        color text=active ? TEXT:hot ? TEXT:MUTED;
        if (hot || active) {
            color bg=active ? ACTIVE:GLASS;
            rounded(b,12,bg,bg,hot ? ACCENT:bg,256);
        }
        icon(i,27,y+10,active ? ACCENT:text);
        if (active) rounded((box){14,y+7,3,4+22*(int)ease(page_start,frame_time,FAST_TICKS)/256},1,ACCENT,ACCENT,ACCENT,256);
        if (width>=190)
            label(60,y+9,titles[i],MEDIUM,text);
        else if (hot && width==76)
            caption(84,y+10,132,titles[i],SMALL,HIGHLIGHT);
    }
    if (!compact) label(26,685,"SIMULATION",SMALL,MUTED);
}
static void topbar(void) {
    char buf[40];
    rounded((box){230,16,36,38},11,TINT,TINT,EDGE,256);
    icon(I_LAYERS,238,25,HIGHLIGHT);
    caption(278,24,160,places[1].name,BOLD,TEXT);
    status(458,25,client.stale ? client.status:client.secure ? "TLS verified":"Disconnected",client.stale ? WARN:client.secure ? OK:OFF);
    icon(I_SIGNAL,586,25,client.stale ? WARN:HIGHLIGHT);
    label(615,25,number(buf,"WS-0",client.node),SMALL,MUTED);
    stamp(687,25,mall.server_time);
    glyph_button(810,16,I_BELL,ALERTS);
    unsigned alerts=0;
    if (permitted(CASES))
        for (unsigned i=1;i<=place_count;i++)
            alerts+=mall.devices[i].stage==RAISED || mall.devices[i].stage==ASSIGNED;
    if (alerts>prior_alerts && !quiet) {
        alert_start=frame_time;
        moving=true;
    }
    prior_alerts=alerts;
    if (alerts) {
        int radius=5+(quiet ? 0:(256-ease(alert_start,frame_time,SLIDE_TICKS))/48);
        rounded((box){841-radius,21-radius,2*radius,2*radius},radius,WARN,WARN,INK,256);
    }
    glyph_button(860,16,I_SETTINGS,OPTIONS);
    bool hot=clickable((box){910,10,199,52},OPTIONS,false);
    icon(I_USER,920,24,hot ? HIGHLIGHT:MUTED);
    caption(950,12,158,client.name,MEDIUM,TEXT);
    label(950,35,roles[client.role],SMALL,MUTED);
    button(1122,17,118,"Log out",SIGNOUT,false,client.busy);
    line(230,72,1240,72,EDGE);
}
static void drawer_view(void) {
    view.count=0;
    int x=808+(256-ease(drawer_start,frame_time,FAST_TICKS))/5;
    floating((box){x,80,440,594},PANEL);
    glyph_button(x+382,99,I_CLOSE,CLOSE_DRAWER);
    label(x+25,102,drawer==OPTIONS ? "Settings":"Notifications",METRIC,TEXT);
    if (drawer==OPTIONS) {
        label(x+26,165,"Appearance",BOLD,HIGHLIGHT);
        const char *settings[]={"Compact sidebar","Reduce motion","Performance mode","Open map in 3D","Start in orthographic view"};
        unsigned acts[]={RAIL,MOTION,QUALITY,START3,ORTHO_PREF};
        bool values[]={compact,reduced_motion,performance,prefer3,prefer_ortho};
        for (int i=0;i<5;i++) {
            int y=204+56*i;
            bool hot=clickable((box){x+22,y,392,46},acts[i],false);
            label(x+26,y+10,settings[i],BODY,hot ? HIGHLIGHT:TEXT);
            toggle(x+358,y+9,values[i],hot);
        }
        button(x+26,489,382,"Save workstation preferences",SAVE_PREFS,true,false);
        label(x+26,542,saved ? saved:profile==2 ? "MallOS   /   Performance":profile ? "MallOS   /   Balanced":"MallOS   /   Quality",BODY,HIGHLIGHT);
        bool hot=clickable((box){x+22,567,392,42},QUIET,false);
        label(x+26,578,"Quiet notification badge",BODY,hot ? HIGHLIGHT:TEXT);
        toggle(x+358,574,quiet,hot);
        caption(x+26,620,380,client.status,BODY,TEXT);
        // Keep existing tab order and pointer targets stable.
        button(x+228,157,180,midnight ? "Theme   /   Midnight":"Theme   /   Graphite",APPEARANCE,true,false);
    } else {
        unsigned n=0;
        if (permitted(CASES)) {
            for (unsigned i=1;i<=place_count && n<6;i++) {
                struct state *s=mall.devices+i;
                if (s->stage!=RAISED && s->stage!=ASSIGNED) continue;
                int y=162+n++*62;
                bool hot=clickable((box){x+16,y,408,58},CASE_LINK+i,false);
                icon(I_ALERT,x+26,y+17,critical(s) ? RED:WARN);
                caption(x+60,y+3,325,places[i].name,MEDIUM,hot ? HIGHLIGHT:TEXT);
                label(x+60,y+27,stages[s->stage],SMALL,MUTED);
            }
            button(x+24,601,390,"All incidents",CASES,true,false);
        }
        if (!n) {
            label(x+26,165,"Recent activity",BOLD,HIGHLIGHT);
            for (int i=0;i<5 && client.feed[i].number;i++) {
                stamp(x+26,209+i*73,client.feed[i].timestamp);
                caption(x+26,232+i*73,382,client.feed[i].text,BODY,TEXT);
            }
            if (!client.feed[0].number) label(x+26,222,"No updates yet",BODY,MUTED);
        }
    }
}
