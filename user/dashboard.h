static void tile(int x,int y,const char *title,const char *value,const char *note,unsigned destination) {
    box b={x,y,238,107};
    bool hot=clickable(b,destination,false);
    panel(b,CARD,hot ? CYAN:EDGE);
    label(x+16,y+12,title,SMALL,MUTED);
    label(x+16,y+38,value,BOLD,CYAN);
    label(x+16,y+75,note,SMALL,TEXT);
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
    if (client.role==TENANT) {
        unsigned low=0,empty=0,stock=0;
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
    panel((box){232,400,992,280},PANEL,EDGE);
    label(250,416,"Recent events",BOLD,TEXT);
    label(771,421,client.role==TENANT ? "Private shop feed":number(a,"Online stations    ",mall.presence),SMALL,MUTED);
    stamp(1070,421,mall.server_time);
    for (unsigned i=0;i<5;i++) {
        const struct update *u=client.feed+i;
        if (!u->number) break;
        int y=470+i*40;
        line(250,y-10,1206,y-10,EDGE);
        label(250,y,number(a,"#",u->number),SMALL,CYAN);
        stamp(384,y,u->timestamp);
        label(568,y,u->text,BODY,TEXT);
    }
}
