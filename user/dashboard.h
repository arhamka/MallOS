static void tile(int x,int y,const char *title,const char *value,const char *note,unsigned destination) {
    box b={x,y,238,107};
    bool hot=clickable(b,destination,false);
    color ink=destination==CASES && value[0]!='0' ? WARN:
              destination==MAP || destination==POWER ? HIGHLIGHT:theme(0xc5b8ed,0x98bfff);
    rounded((box){x,y+3,238,107},18,INK,INK,INK,256);
    rounded(b,18,blend(CARD,ink,hot ? 38:12),PANEL,hot ? ink:EDGE,256);
    rounded((box){x+187,y+13,36,36},13,blend(PANEL,ink,36),blend(PANEL,ink,24),blend(PANEL,ink,36),256);
    icon(destination,x+195,y+21,ink);
    caption(x+16,y+12,166,title,SMALL,MUTED);
    enum face face=measure(value,METRIC)<=166 ? METRIC:BOLD;
    caption(x+16,y+35,166,value,face,TEXT);
    caption(x+16,y+75,206,note,SMALL,ink);
}

static void distribution(unsigned low,unsigned empty) {
    rounded((box){899,400,324,280},16,theme(0x29292d,0x142338),PANEL,EDGE,256);
    bool tenant=client.role==TENANT;
    label(919,417,tenant ? "Stock levels":"Device availability",BOLD,TEXT);
    icon(I_PULSE,1179,416,HIGHLIGHT);
    static const char *const kinds[]={"Cameras","Doors","Meters","Lighting","PA"};
    static const char *const states[]={"In stock","Low","Empty"};
    int y=459;
    for (unsigned k=0;k<(tenant ? 3:5);k++) {
        unsigned total=0,n=0;
        color ink=OK;
        if (tenant) {
            total=mall.products;
            n=k==0 ? total-low-empty:k==1 ? low:empty;
            ink=k==0 ? OK:k==1 ? WARN:RED;
        } else {
            for (unsigned j=1;j<=place_count;j++)
                if (places[j].kind==CAMERA+k) {
                    total++;
                    n+=mall.devices[j].health==FRESH;
                }
            if (!total) continue;
            if (n<total) ink=WARN;
        }
        char buf[32];
        char *p=decimal(buf,n);
        *p++='/';
        decimal(p,total);
        label(919,y,tenant ? states[k]:kinds[k],SMALL,TEXT);
        label(1200-measure(buf,SMALL),y,buf,SMALL,ink);
        rounded((box){919,y+26,281,5},2,EDGE,EDGE,EDGE,256);
        if (total && n) rounded((box){919,y+26,281*n/total,5},2,ink,ink,ink,256);
        y+=42;
    }
}
static void dashboard(void) {
    char a[48],b[48];
    unsigned online=0,cameras=0,doors=0,open=0,light=0,pa=0,cases=0,own=0,stores=0,
        lamps=0,playing=0,watts=0,meters=0,timers=0,failed=0;
    for (unsigned i=1;i<=place_count;i++) {
        const struct place *p=places+i;
        const struct state *s=mall.devices+i;
        bool fresh=s->health==FRESH;
        if (p->kind==SHOP) {
            stores+=mall.shops[i].open;
            if (client.shop==p->unit) own=i;
        }
        if (p->kind<CAMERA) continue;
        online+=fresh;
        failed+=!fresh;
        cases+=s->stage==RAISED || s->stage==ASSIGNED;
        if (p->kind==CAMERA) cameras+=fresh && !s->bits;
        if (p->kind==DOOR) {
            doors+=fresh;
            open+=fresh && (s->bits&OPENED);
        }
        if (p->kind==LIGHT) {
            light+=fresh;
            lamps+=fresh && s->bits;
            timers+=mall.timers[i].enabled;
        }
        if (p->kind==SPEAKER) {
            pa+=fresh;
            playing+=fresh && s->bits;
        }
        if (p->kind==METER && mall.power.mask&(1u<<((i-116)/3))) {
            meters++;
            watts+=mall.power.power[(i-116)/3].watts;
        }
    }
    unsigned low=0,empty=0,stock=0;
    if (client.role==TENANT) {
        for (unsigned j=0;j<mall.products;j++) {
            const struct product *p=mall.items+j;
            low+=p->status==LOW;
            empty+=p->status==EMPTY;
            stock+=p->stock;
        }
        tile(232,150,number(a,"UNIT ",client.shop),places[own].name,mall.shops[own].open ? "Open":"Closed",DIRECTORY);
        tile(483,150,"STOCK",number(a,"",stock),"View inventory",STOCK);
        tile(734,150,"LOW STOCK",number(a,"",low),"At or below threshold",STOCK);
        tile(985,150,"EMPTY",number(a,"",empty),"Restock items",STOCK);
        tile(232,270,"DIRECTORY",number(a,"",stores),"Shops open",DIRECTORY);
        tile(483,270,"FLOOR MAP",places[places[own].floor].name,"Locate my shop",MAP);
        tile(734,270,"MOVEMENTS",number(a,"",mall.movements),"Recent changes",STOCK);
        tile(985,270,"REPORTS","My shop","Inventory and alerts",ANALYSIS);
    } else {
        tile(232,150,"INCIDENTS",number(a,"",cases),"Review open cases",CASES);
        tile(483,150,"DEVICES ONLINE",number(a,"",online),number(b,"Other states    ",failed),MAP);
        if (client.role==FACILITIES) {
            tile(734,150,"ORDINARY DOORS",number(a,"",doors),"Online controllers",ACCESS);
            tile(985,150,"LIGHTING RULES",number(a,"",timers),"Enabled schedules",LIGHTS);
        } else {
            tile(734,150,"CCTV",number(a,"",cameras),"Feeds with signal",CAMERAS);
            tile(985,150,"OPEN DOORS",number(a,"",open),number(b,"Online    ",doors),ACCESS);
        }
        if (client.role==SECURITY) {
            tile(232,270,"MAP","Security","View device layers",MAP);
            tile(483,270,"SHOPS",number(a,"",stores),"Public listings open",DIRECTORY);
        } else {
            tile(232,270,"CURRENT DEMAND",meters ? fixed3(a,watts," kW"):"No data",number(b,"Online meters    ",meters),POWER);
            tile(483,270,"LIGHTS ON",number(a,"",lamps),number(b,"Online    ",light),LIGHTS);
        }
        tile(734,270,"PA PLAYING",number(a,"",playing),number(b,"Online    ",pa),AUDIO);
        tile(985,270,"REPORTS","Operations","Activity and trends",ANALYSIS);
    }
    distribution(low,empty);
    panel((box){232,400,650,280},PANEL,EDGE);
    label(250,416,"Recent events",BOLD,TEXT);
    label(509,421,client.role==TENANT ? "Private shop feed":number(a,"Online stations    ",mall.presence),SMALL,MUTED);
    stamp(735,421,mall.server_time);
    for (unsigned i=0;i<5;i++) {
        const struct update *u=client.feed+i;
        if (!u->number) break;
        int y=470+i*40;
        line(250,y-10,861,y-10,EDGE);
        label(250,y,number(a,"#",u->number),SMALL,HIGHLIGHT);
        stamp(334,y,u->timestamp);
        caption(466,y,395,u->text,BODY,TEXT);
    }
}
