#include "client.h"
#include "ui.h"
#include "preview.h"
#include "db.h"
#include "permissions.h"
#include <string.h>

enum { RAIL=1200, OPTIONS, ALERTS, CLOSE_DRAWER, MOTION, QUALITY, START3, ORTHO_PREF, QUIET, SAVE_PREFS, APPEARANCE, CASE_LINK=1300 };
static bool compact,moving;
static long hover_start=-500,chart_start=-500,dialog_start=-500,alert_start=-500;
static bool dialog_open,stale_view;
static unsigned prior_alerts;
#include "preferences.h"
static unsigned drawer;
static long rail_start=-500,drawer_start=-500,page_start=-500,frame_time,next_paint;
enum screen { HOME, MAP, CAMERAS, ACCESS, CASES, DIRECTORY, POWER, LIGHTS, AUDIO, STOCK, ANALYSIS, PEOPLE, SCREENS };
enum action_id { SIGNOUT=20, PREV, NEXT, LEVEL, REGION, FILTER, SEVERITY, MAGNIFY,
    WEST, EAST, NORTH, SOUTH, SEARCH, LOCATE, DETAILS, APPLY, CANCEL, CONFIRM,
    EXPAND, RELATED, REGISTRY, GRID, RANGE, STYLE, SLIDER, SUBMIT, EDIT_RULE, RESUME,
    TEMPLATE_PREV, TEMPLATE_NEXT, ENABLE, DAILY, QUICK, REVIEW, DISMISS,
    ZONE_PAGE, NEW_ITEM=55, ALTER_ITEM, ADJUST, RETIRE, EDIT_CONTACT, STOCK_FILTER, OLDER, NEWER, SHOP_TOGGLE,
    CATEGORY, PLUS, MINUS, REPORT_TYPE, REPORT_ITEM, ITEM_ID=600,
    INPUT_ID=70, DAY_ID=80, PRESET_ID=90, FLOOR_ID=100, SELECT_ID=300, HISTORY_ID=500,
    TEAM_USERS=900, TEAM_NODES, TEAM_AUDIT, TEAM_BACK, TEAM_NEXT, TEAM_LAST,
    TEAM_EDIT, TEAM_TOGGLE, TEAM_ROLE, TEAM_COMMIT, SAVE_FRAME, MEMBER_ID=1000 };
enum { ROWS=7 };
#define RED DANGER
#define ACTIVE TINT
static const char *const titles[]={"Overview","Floor map","CCTV","Doors","Incidents","Shops","Energy","Lighting","PA zones","Inventory","Reports","Administration"};
static const char *const roles[]={"","Administrator","Mall Manager","Security Operator","Facilities","Tenant"};
static const char *const health[]={"Unknown","Online","Stale","Offline"};
static const char *const stages[]={"Clear","Open","Acknowledged","Resolved"};
static const char *const results[]={"No commands","Pending","Confirmed","Failed","Unknown"};
static const char *const categories[]={"All categories","Fashion","Home","Gifts","Technology","Dining"};
static struct control controls[128];
static unsigned actions[128],held;
static struct view view={controls,0,-1,-1,-1,0};
static struct control search;
static unsigned screen,selected,level,zone,filter,severity,offset,zoom,history_id;
static unsigned confirm_op,confirm_id,confirm_value,confirm_version;
static int dx,dy;
static bool enlarged,grid;
static unsigned history_device,span,item_focus,stock_filter,move_offset,draft_category;
static bool bars;
static unsigned matched[MAX_PLACES+ARCHIVE+1],matches;

static bool permitted(unsigned i) {
    if (i==POWER || i==LIGHTS) return mall.extended && facility_access(client.role,METER);
    if (i==PEOPLE) return mall.extended && client.role==ADMIN;
    if (i==ANALYSIS) return mall.extended;
    if (i==STOCK) return mall.extended && client.role==TENANT;
    if (i==AUDIO) return mall.extended && facility_access(client.role,SPEAKER);
    return i==CAMERAS ? rights(client.role,CCTV)&VIEW :
           i==ACCESS ? rights(client.role,DOORS)&VIEW :
           i==CASES ? rights(client.role,INCIDENTS)&VIEW : true;
}
static unsigned next_kind(unsigned i,unsigned kind,unsigned floor) {
    for (i++;i<=place_count;i++)
        if (places[i].kind==kind && (!floor || places[i].floor==floor))
            return i;
    return 0;
}
static const char *number(char *buf,const char *prefix,unsigned n) {
    size_t length=strlen(prefix);
    memcpy(buf,prefix,length);
    decimal(buf+length,n);
    return buf;
}
static void stamp(int x,int y,unsigned t) {
    char buf[]="00:00:00 UTC";
    if (!t) {
        label(x,y,"No report",SMALL,MUTED);
        return;
    }
    t%=86400;
    for (int i=6;i>=0;i-=3) {
        buf[i]='0'+t%60/10;
        buf[i+1]='0'+t%10;
        t/=60;
    }
    label(x,y,buf,SMALL,MUTED);
}
static bool clickable(box b,unsigned action,bool disabled) {
    if (view.count>=128 || (confirm_op && action!=CANCEL && action!=CONFIRM))
        return false;
    int i=view.count++;
    controls[i]=(struct control){.kind=NAV,.bounds=b,.disabled=disabled};
    actions[i]=action;
    return !disabled && (view.hover==i || view.focus==i);
}
static void button(int x,int y,int w,const char *text,unsigned action,bool active,bool disabled) {
    box b={x,y,w,38};
    bool hot=clickable(b,action,disabled);
    bool pressed=hot && view.pressed==view.count-1;
    unsigned heat=hot ? ease(hover_start,frame_time,FAST_TICKS):0;
    color base=pressed ? ACCENT:active ? ACTIVE:blend(CARD,GLASS,heat);
    color outline=hot ? TEXT:active ? theme(0x537299,ACCENT):EDGE;
    rounded(b,RADIUS,blend(base,TEXT,hot ? 16:6),base,outline,256);
    label(x+(w-measure(text,SMALL))/2,y+9,text,SMALL,disabled ? OFF:pressed ? CANVAS:active ? theme(0xd6ebff,HIGHLIGHT):TEXT);
}
static int lower(int c) { return c>='A' && c<='Z' ? c+32:c; }
static bool contains(const char *s) {
    if (!search.length)
        return true;
    for (;*s;s++) {
        unsigned j=0;
        while (j<search.length && s[j] && lower(s[j])==lower(search.text[j]))
            ++j;
        if (j==search.length)
            return true;
    }
    return false;
}
static bool match(unsigned id) {
    char buf[32];
    struct place *p=places+id;
    return contains(p->name) || contains(number(buf,"#",id)) ||
           (p->unit && contains(number(buf,"Unit ",p->unit)));
}
static color tone(const struct state *s) {
    return s->active ? RED:s->health==LATE ? WARN:s->health==FRESH ? OK:OFF;
}
static const char *condition(const struct state *s) {
    if (s->suspended) return "Suspended";
    if (s->health!=FRESH)
        return health[s->health];
    if (s->active)
        return fault_name(s->active);
    unsigned kind=places[s->device].kind;
    if (kind==LIGHT) return s->bits ? "Lights on":"Lights off";
    if (kind==SPEAKER) return s->bits ? "Playing":"Idle";
    if (kind==METER) return "Normal";
    return kind==CAMERA ? "Signal OK":
           s->bits&OPENED ? "Open":s->bits&LOCKED_BIT ? "Locked":"Closed";
}
static bool critical(const struct state *s) { return s->cause&(FORCED_OPEN|SIGNAL_LOSS|EXCESS_LOAD|BAD_READING); }
static void reset_form(void);
static void admin_reset(void);
static void report_reset(void);
static unsigned report_device;
static void close3(void);
static void default_map(void);
static void route(unsigned page,unsigned id) {
    close3();
    reset_form();
    report_reset();
    admin_reset();
    need_registry(page==PEOPLE);
    need_activity(page==LIGHTS || page==AUDIO || page==ANALYSIS);
    history_device=span=0;
    item_focus=stock_filter=move_offset=0;
    drawer=0;
    chart_start=page_start=now();
    screen=page;
    selected=id;
    level=page==MAP ? (id ? places[id].floor:next_kind(0,FLOOR,0)):0;
    offset=zone=filter=severity=history_id=dx=dy=0;
    zoom=1;
    grid=enlarged=false;
    clear(&search);
    for (unsigned i=0;i<TILES;i++)
        watch_camera(i,(!i && page==CAMERAS) ? id:0);
    mall.notice=NULL;
    view.focus=view.hover=view.pressed=-1;
    if (page==MAP && prefer3 && !id) default_map();
    print("Center page=%u selection=%u floor=%u",page,id,level);
}
void center_preferences(void) {
    load_preferences();
    profile=call(DISPLAY_PROFILE,0,0);
    if (profile==2) performance=reduced_motion=true;
    print("Display profile=%u",profile);
}
void center_reset(void) {
    crypto_wipe(controls,sizeof(controls));
    confirm_op=held=view.count=view.buttons=prior_alerts=0;
    dialog_open=stale_view=false;
    hover_start=dialog_start=alert_start=-500;
    route(HOME,0);
}
static void summary(int x,int y,const char *key,unsigned v,const char *suffix,unsigned page) {
    char buf[32];
    box b={x,y,238,116};
    bool hot=clickable(b,page,false);
    panel(b,CARD,hot ? HIGHLIGHT:EDGE);
    label(x+18,y+14,key,SMALL,MUTED);
    number(buf,"",v);
    label(x+18,y+44,buf,TITLE,HIGHLIGHT);
    label(x+18,y+85,suffix,SMALL,TEXT);
}
static void overview(void) {
    unsigned online=0,total=0,doors=0,open=0,cameras=0,live=0,cases=0,shops=0,own=0;
    unsigned stale=0,offline=0;
    for (unsigned i=1;i<=place_count;i++) {
        struct place *p=places+i;
        struct state *s=mall.devices+i;
        if (p->kind==SHOP) {
            shops++;
            if (client.shop==p->unit)
                own=i;
        }
        if (p->kind<CAMERA)
            continue;
        total++;
        online+=s->health==FRESH;
        stale+=s->health==LATE;
        offline+=s->health==DISCONNECTED;
        cases+=s->stage==RAISED || s->stage==ASSIGNED;
        if (p->kind==CAMERA) {
            cameras++;
            live+=s->health==FRESH && !s->bits;
        } else if (p->kind==DOOR) {
            doors++;
            open+=s->health==FRESH && !!(s->bits&OPENED);
        }
    }
    char buf[32];
    if (own) {
        summary(232,162,"YOUR UNIT",client.shop,places[own].name,DIRECTORY);
        summary(486,162,"DIRECTORY",shops,"Public listings",DIRECTORY);
    } else {
        summary(232,162,"ACTIVE INCIDENTS",cases,"Review incidents",CASES);
        if (permitted(CAMERAS))
            summary(486,162,"CAMERAS WITH SIGNAL",live,number(buf,"Registered    ",cameras),CAMERAS);
        else
            summary(486,162,"SHOPS",shops,"Directory",DIRECTORY);
        summary(740,162,"OPEN DOORS",open,number(buf,"Registered    ",doors),ACCESS);
        summary(994,162,"DEVICES ONLINE",online,number(buf,"Registered    ",total),MAP);
        label(232,304,number(buf,"Stations online   ",mall.presence),BODY,TEXT);
        label(530,304,number(buf,"Stale   ",stale),BODY,stale ? WARN:MUTED);
        label(760,304,number(buf,"Offline   ",offline),BODY,offline ? WARN:MUTED);
        label(990,304,number(buf,"Unknown   ",total-online-stale-offline),BODY,MUTED);
    }
    panel((box){232,360,1000,311},PANEL,EDGE);
    label(254,380,"Event timeline",BOLD,TEXT);
    label(998,384,"Ordered by Core sequence",SMALL,MUTED);
    for (unsigned i=0;i<5;i++) {
        struct update *u=client.feed+i;
        if (!u->number)
            break;
        int y=437+i*46;
        line(254,y-10,1210,y-10,EDGE);
        label(254,y,number(buf,"#",u->number),SMALL,HIGHLIGHT);
        stamp(383,y,u->timestamp);
        label(600,y,u->text,BODY,TEXT);
    }
}
static void find_box(int x,int y,int w) {
    box b={x,y,w,38};
    if (confirm_op || view.count>=128)
        return;
    int i=view.count;
    clickable(b,SEARCH,false);
    search.bounds=b;
    search.kind=FIELD;
    search.caption=screen==STOCK ? "Search SKU or name":"Search name or #ID";
    controls[i]=search;
    struct view field={&search,1,view.focus==i ? 0:-1,view.hover==i ? 0:-1,-1,0};
    draw_controls(&field);
}
static const char *fixed3(char *buf,uint64_t value,const char *unit);
static bool mapped(struct place *p);
static void map_details(void) {
    int x=970;
    char buf[32];
    struct place *p=places+selected;
    panel((box){950,210,298,400},PANEL,EDGE);
    label(x,228,"SELECTION",SMALL,HIGHLIGHT);
    if (!selected) {
        label(x,270,"Select a marker, shop",BODY,TEXT);
        label(x,300,"or zone on the plan.",BODY,TEXT);
        return;
    }
    label(x,264,p->name,BOLD,TEXT);
    label(x,295,places[p->floor].name,SMALL,MUTED);
    label(x,321,number(buf,"Anchor   #",selected),SMALL,MUTED);
    if (p->kind==ZONE) {
        unsigned total=0;
        for (unsigned i=1;i<=place_count;i++) {
            if (places[i].zone!=selected || !mapped(places+i)) continue;
            if (total>=offset && total<offset+5)
                button(x,351+39*(total-offset),244,places[i].name,SELECT_ID+i,false,false);
            total++;
        }
        if (!total) label(x,355,"No linked items",SMALL,MUTED);
        if (total>5) button(x,554,244,offset ? "First items":"More items",ZONE_PAGE,false,false);
        return;
    }
    label(x,358,places[p->zone].name,BODY,TEXT);
    if (p->kind==SHOP) {
        label(x,397,categories[p->category],BODY,HIGHLIGHT);
        label(x,434,number(buf,"Unit ",p->unit),BODY,TEXT);
        if (mall.extended) label(x,473,mall.shops[selected].open ? "Open":"Closed",BODY,MUTED);
    } else {
        struct state *s=mall.devices+selected;
        status(x,404,condition(s),tone(s));
        label(x,440,health[s->health],BODY,TEXT);
        if (p->kind==METER) {
            unsigned i=(selected-BASE_PLACES-1)/3;
            label(x+102,440,mall.power.mask&(1u<<i) ? fixed3(buf,mall.power.power[i].watts," kW"):"--",SMALL,HIGHLIGHT);
        }
        if (p->kind==LIGHT && s->health==FRESH)
            label(x+103,440,number(buf,"Level %   ",s->bits),SMALL,HIGHLIGHT);
        stamp(x,467,s->reported);
        if (client.role==1)
            button(x,500,244,s->suspended ? "Resume device":"Suspend device",REGISTRY,false,
                   s->active || s->stage==RAISED || s->stage==ASSIGNED ||
                   mall.pending || s->outcome==PENDING || client.stale);
    }
    button(x,542,244,"Open details",DETAILS,true,false);
}
static box transformed(const struct place *p) {
    int x=232+p->x*zoom-dx,y=210+p->y*zoom-dy;
    box b={x,y,p->w*zoom,p->h*zoom};
    if (p->kind>=CAMERA)
        b=(box){x-17,y-15,34,30};
    int right=b.x+b.w,bottom=b.y+b.h;
    if (b.x<232) b.x=232;
    if (b.y<210) b.y=210;
    b.w=(right>932 ? 932:right)-b.x;
    b.h=(bottom>610 ? 610:bottom)-b.y;
    return b;
}
static bool mapped(struct place *p) {
    if (p->floor!=level || p->kind<ZONE) return false;
    if (p->kind==ZONE) return true;
    if (!match(p->id)) return false;
    if (filter==7) {
        unsigned stage=mall.devices[p->id].stage;
        return stage==RAISED || stage==ASSIGNED;
    }
    return !filter || p->kind==filter+3;
}
static void floor_map(void) {
    if (!level)
        return;
    int x=232;
    for (unsigned i=1;i<=place_count;i++)
        if (places[i].kind==FLOOR) {
            button(x,150,122,places[i].name,FLOOR_ID+i,level==i,false);
            x+=130;
        }
    find_box(756,150,236);
    const char *const layers[]={"All layers","Shops","Cameras","Doors","Energy","Lighting","PA","Open incidents"};
    button(1004,150,180,layers[filter],FILTER,filter,false);
    fill((box){232,210,700,400},theme(0x202023,0x102036));
    // Register foreground targets first. Paint in the opposite order.
    for (int pass=0;pass<2;pass++)
        for (unsigned k=1;k<=place_count;k++) {
            unsigned id=pass ? k:place_count-k+1;
            struct place *p=places+id;
            if (!mapped(p))
                continue;
            box b=transformed(p);
            if (b.h<8 || b.w<8)
                continue;
            if (!pass) {
                clickable(b,SELECT_ID+id,false);
                continue;
            }
            bool hot=false;
            for (int i=0;i<view.count;i++)
                if (actions[i]==SELECT_ID+id && (i==view.hover || i==view.focus))
                    hot=true;
            color edge=id==selected ? HIGHLIGHT:hot ? TEXT:theme(0x68686e,0x33516c);
            if (p->kind>=CAMERA) {
                struct state *s=mall.devices+id;
                const char *mark=p->kind==CAMERA ? "C":p->kind==DOOR ? "D":
                    p->kind==METER ? "E":p->kind==LIGHT ? "L":"P";
                const char *flag=s->active ? "!":s->health==FRESH ?
                    p->kind==LIGHT ? s->bits ? "+":"0":p->kind==SPEAKER && s->bits ? ">":"+":
                                 s->health==LATE ? "~":s->health==DISCONNECTED ? "-":"?";
                panel(b,id==selected ? ACTIVE:CANVAS,hot || id==selected ? edge:tone(s));
                if (b.w>=31 && b.h>=25) {
                    label(b.x+4,b.y+4,mark,SMALL,TEXT);
                    label(b.x+18,b.y+4,flag,SMALL,tone(s));
                }
            } else {
                bool shop=p->kind==SHOP;
                panel(b,id==selected ? ACTIVE:shop ? theme(0x39393e,0x203855):theme(0x2d2d31,0x14283e),edge);
                if (p->h==42 && zoom==1 && b.w==700 && !mall.extended) {
                    char short_name[10]={0};
                    for (unsigned j=0;j<9 && p->name[j] && p->name[j]!=' ';j++)
                        short_name[j]=p->name[j];
                    if (measure(short_name,SMALL)<=76)
                        label(b.x+80,b.y+11,short_name,SMALL,MUTED);
                }
                if (b.w>measure(p->name,SMALL)+10 && b.h>=24 && (shop || p->h>=60))
                    label(b.x+7,b.y+(shop ? b.h/2-10:4),p->name,SMALL,shop ? TEXT:HIGHLIGHT);
            }
            if (id==selected && b.w>5 && b.h>5)
                border((box){b.x+2,b.y+2,b.w-4,b.h-4},HIGHLIGHT);
        }
    map_details();
    label(232,641,mall.extended ? "C Camera   D Door   E Energy   L Light   P PA   ! Fault   ~ Stale   - Offline":
          "C Camera     D Door     + Online     ~ Stale     - Offline     ? Unknown     ! Fault",SMALL,MUTED);
    button(868,631,88,zoom==1 ? "Zoom +":"Fit",MAGNIFY,false,false);
    const char *const pan[]={"Left","Right","Up","Down"};
    for (int i=0;i<4;i++)
        button(965+71*i,631,66,pan[i],WEST+i,false,zoom==1);
}
static void image(int x,int y,int scale,unsigned slot) {
    const struct preview_tile *tile=mall.tiles+slot;
    struct state *s=mall.devices+tile->desired;
    if (!tile->desired || tile->frame_id!=tile->desired || s->health!=FRESH || s->bits || client.stale) {
        label(x,y+30,"Synthetic feed unavailable",BODY,MUTED);
        return;
    }
    for (unsigned i=0;i<FRAME_BYTES*2;i++) {
        fill((box){x+(int)(i%24)*scale,y+(int)(i/24)*scale,scale,scale},preview_pixel(tile->image,i));
    }
}
static const struct state *row_state(unsigned key) {
    return key>=HISTORY_ID ? mall.history+key-HISTORY_ID:mall.devices+key;
}
static unsigned row_id(unsigned key) {
    return key>=HISTORY_ID ? row_state(key)->device:key;
}
static bool include(unsigned key) {
    unsigned i=row_id(key);
    const struct state *s=row_state(key);
    const struct place *p=places+i;
    if ((history_device && history_device!=i) || !match(i) || (level && p->floor!=level) || (zone && p->zone!=zone))
        return false;
    if (screen==DIRECTORY)
        return p->kind==SHOP && (!filter || p->category==filter);
    if (screen==CASES)
        return s->stage && (key>=HISTORY_ID || s->stage!=RESOLVED) &&
            (!filter || filter==s->stage) && (!severity || (severity==2)==critical(s));
    if (p->kind!=(screen==CAMERAS ? CAMERA:DOOR))
        return false;
    if (filter==4) return !!s->active;
    if (filter==5) return s->health==FRESH && (s->bits&OPENED);
    if (filter==6) return s->health==FRESH && (s->bits&LOCKED_BIT);
    return !filter || s->health==filter;
}
static void details(unsigned key) {
    char buf[32];
    struct place *p=places+selected;
    const struct state *s=row_state(key);
    int x=848;
    rounded((box){826,218,418,452},16,theme(0x303034,0x16293e),PANEL,EDGE,256);
    if (!selected) {
        label(x,258,"Select an item",BODY,MUTED);
        return;
    }
    label(x,236,p->name,BOLD,TEXT);
    label(1140,240,number(buf,"#",selected),SMALL,HIGHLIGHT);
    label(x,274,places[p->floor].name,SMALL,MUTED);
    label(x+160,274,places[p->zone].name,SMALL,MUTED);
    button(x,611,160,"Show on map",LOCATE,false,false);
    if (screen==DIRECTORY) {
        if (mall.extended) {
            const struct listing *l=mall.shops+selected;
            label(x,316,categories[p->category],BODY,HIGHLIGHT);
            label(x+202,316,number(buf,"Unit   ",p->unit),BODY,TEXT);
            status(x,360,l->open ? "Open":"Closed",l->open ? OK:OFF);
            char times[]="00:00 - 00:00";
            for (unsigned i=0;i<2;i++) {
                unsigned minute=i ? l->until:l->from;
                char *out=times+8*i;
                out[0]+=(minute/60)/10;
                out[1]+=(minute/60)%10;
                out[3]+=minute%60/10;
                out[4]+=minute%10;
            }
            label(x+202,360,times,SMALL,TEXT);
            label(x,401,"PUBLIC CONTACT",SMALL,MUTED);
            label(x,432,l->contact,SMALL,TEXT);
            if (l->tenant) label(x,477,number(buf,"Assigned account   #",l->tenant),SMALL,HIGHLIGHT);
            if (client.role==ADMIN || client.role==MANAGER || client.shop==p->unit)
                button(x,534,285,client.role==TENANT ? "Edit my contact":"Manage listing",
                       EDIT_CONTACT,false,client.stale || mall.pending);
            if (client.shop==p->unit) button(x+175,611,177,"Inventory",STOCK,true,false);
            return;
        }
        label(x,336,categories[p->category],BOLD,HIGHLIGHT);
        label(x,393,number(buf,"Unit   ",p->unit),BODY,TEXT);
        status(x,439,p->flags ? "Open":"Closed",p->flags ? OK:OFF);
        if (client.shop==p->unit)
            label(x,495,"Assigned to your account",BODY,HIGHLIGHT);
        return;
    }
    if (screen==CASES) {
        label(x,320,number(buf,"Incident   #",s->incident),BOLD,TEXT);
        status(x+242,322,critical(s) ? "Critical":"Warning",critical(s) ? RED:WARN);
        label(x,363,fault_name(s->cause),BODY,TEXT);
        label(x+194,363,stages[s->stage],SMALL,HIGHLIGHT);
        label(x,404,"Opened",SMALL,MUTED);
        stamp(x+190,404,s->created);
        label(x,436,"Last change",SMALL,MUTED);
        stamp(x+190,436,s->updated);
        label(x,468,number(buf,"Latest event    #",s->version),SMALL,MUTED);
        label(x,501,s->active ? "Fault active":"Condition cleared",SMALL,s->active ? WARN:OK);
        if (s->operator_id)
            label(x,540,number(buf,"Acknowledged by user ",s->operator_id),SMALL,TEXT);
        if (s->closer)
            label(x,568,number(buf,"Resolved by user ",s->closer),SMALL,TEXT);
        if (s->stage!=RESOLVED)
            button(x+176,611,190,s->stage==RAISED ? "Acknowledge":"Resolve",APPLY,true,
                   !(rights(client.role,INCIDENTS)&CHANGE) || client.stale || mall.pending ||
                   (s->stage==ASSIGNED && (s->active || s->health!=FRESH)));
        return;
    }
    status(x,311,health[s->health],tone(s));
    label(x+180,311,condition(s),SMALL,TEXT);
    if (screen==CAMERAS) {
        image(x,349,13,0);
        label(x,574,"SYNTHETIC",SMALL,HIGHLIGHT);
        stamp(x+175,574,mall.tiles[0].frame_id==selected ? mall.tiles[0].stamp:s->reported);
        button(x+170,611,96,"Enlarge",EXPAND,false,false);
        if (rights(client.role,CCTV)&EXPORT)
            button(x+274,611,104,"Export",SAVE_FRAME,true,mall.pending || client.stale ||
                   s->health!=FRESH || s->bits || mall.tiles[0].frame_id!=selected);
        if (s->incident)
            button(x+318,349,68,"Cases",RELATED,false,false);
    } else {
        if (!s->reported) {
            label(x,363,"State unknown",BOLD,MUTED);
            return;
        }
        label(x,363,s->bits&OPENED ? "Open":"Closed",BOLD,s->health==FRESH ? TEXT:MUTED);
        label(x+184,363,s->bits&LOCKED_BIT ? "Locked":"Unlocked",BOLD,TEXT);
        label(x,406,"Last report",SMALL,MUTED);
        stamp(x+184,406,s->reported);
        label(x,448,number(buf,"Request  #",s->request),SMALL,MUTED);
        label(x+184,448,results[s->outcome],SMALL,HIGHLIGHT);
        if (s->incident) {
            label(x,490,number(buf,"Incident  #",s->incident),SMALL,TEXT);
            label(x+184,490,stages[s->stage],SMALL,TEXT);
        }
        label(x,552,"SIMULATED STAFF ACCESS",SMALL,HIGHLIGHT);
        if (s->incident)
            button(x+228,540,145,"Case history",RELATED,false,false);
        button(x+176,611,190,s->bits&LOCKED_BIT ? "Unlock":"Lock",APPLY,true,
               p->flags!=OPERABLE || !(rights(client.role,DOORS)&CHANGE) || client.stale ||
               mall.pending || s->outcome==PENDING || s->health!=FRESH || (s->bits&OPENED));
    }
}
static void listing(void) {
    const char *const states[]={"All states","Online","Stale","Offline","Fault","Open","Locked"};
    const char *const priority[]={"All severities","Warning","Critical"};
    find_box(232,150,250);
    button(494,150,152,level ? places[level].name:"All floors",LEVEL,level,false);
    button(658,150,198,zone ? places[zone].name:"All zones",REGION,zone,false);
    button(868,150,175,screen==DIRECTORY ? categories[filter]:screen==CASES ?
           (filter ? stages[filter]:"All statuses"):states[filter],FILTER,filter,false);
    if (screen==CAMERAS)
        button(1055,150,183,grid ? "List":"Camera grid",GRID,grid,false);
    else if (history_device)
        button(1055,150,183,"All incidents",RELATED,true,false);
    else if (screen==CASES)
        button(1055,150,183,priority[severity],SEVERITY,severity,false);
    matches=0;
    unsigned key=0;
    for (unsigned i=1;i<=place_count;i++)
        if (include(i))
            matched[matches++]=i;
    if (screen==CASES)
        for (unsigned i=0;i<mall.history_count;i++)
            if (include(HISTORY_ID+i))
                matched[matches++]=HISTORY_ID+i;
    if (offset>=matches)
        offset=0;
    if (grid) {
        for (unsigned i=0;i<TILES;i++) {
            unsigned id=offset+i<matches ? matched[offset+i]:0;
            watch_camera(i,id);
            int x=232+(i%2)*508,y=201+(i/2)*216;
            box b={x,y,494,207};
            bool hot=clickable(b,SELECT_ID+id,!id);
            panel(b,PANEL,hot ? ACCENT:EDGE);
            if (id) {
                image(x+10,y+15,11,i);
                label(x+290,y+24,places[id].name,BOLD,TEXT);
                label(x+290,y+63,places[places[id].floor].name,SMALL,MUTED);
                status(x+290,y+101,condition(mall.devices+id),tone(mall.devices+id));
                label(x+290,y+138,"SYNTHETIC",SMALL,HIGHLIGHT);
                stamp(x+290,y+163,mall.tiles[i].frame_id ? mall.tiles[i].stamp:0);
            }
        }
        if (!matches)
            label(250,234,"No matching cameras",BODY,MUTED);
        button(969,640,125,"Previous",PREV,false,!offset);
        button(1104,640,130,"Next",NEXT,false,offset+TILES>=matches);
        return;
    }
    for (unsigned j=0;j<matches;j++) {
        unsigned k=matched[j];
        if (row_id(k)==selected && (k>=HISTORY_ID ? row_state(k)->incident==history_id:!history_id))
            key=k;
    }
    if (!key && matches)
        key=matched[offset];
    selected=row_id(key);
    history_id=key>=HISTORY_ID ? row_state(key)->incident:0;
    panel((box){232,218,577,452},PANEL,EDGE);
    label(252,236,"NAME",SMALL,MUTED);
    label(476,236,"FLOOR",SMALL,MUTED);
    label(642,236,screen==DIRECTORY ? "CATEGORY":"STATUS",SMALL,MUTED);
    if (!matches)
        label(252,308,"No matching records",BODY,MUTED);
    for (unsigned j=offset;j<matches && j<offset+ROWS;j++) {
        unsigned k=matched[j],id=row_id(k);
        const struct place *p=places+id;
        const struct state *s=row_state(k);
        int y=268+(j-offset)*46;
        box b={242,y,557,43};
        bool hot=clickable(b,k>=HISTORY_ID ? k:SELECT_ID+k,false);
        panel(b,k==key ? ACTIVE:hot ? CARD:PANEL,hot ? TEXT:k==key ? ACCENT:PANEL);
        label(252,y+11,p->name,SMALL,TEXT);
        label(476,y+11,places[p->floor].name,SMALL,MUTED);
        if (screen==DIRECTORY)
            label(642,y+11,categories[p->category],SMALL,HIGHLIGHT);
        else if (screen==CASES)
            status(620,y+11,stages[s->stage],s->stage==RESOLVED ? OK:critical(s) ? RED:WARN);
        else
            status(620,y+11,condition(s),tone(s));
    }
    char buf[32];
    label(252,619,number(buf,"Matches    ",matches),SMALL,MUTED);
    button(539,610,125,"Previous",PREV,false,!offset);
    button(674,610,116,"Next",NEXT,false,offset+ROWS>=matches);
    if (screen==CAMERAS)
        for (unsigned i=0;i<TILES;i++)
            watch_camera(i,i ? 0:selected);
    details(key);
}
#include "power_view.h"
#include "controller_view.h"
#include "stock_view.h"
#include "report_view.h"
#include "dashboard.h"
#include "administration.h"

#include "rail.h"
#include "twin.h"
static void default_map(void) { action3(MODE3); }
static void close3(void) {
    menu3=built=twin=animating=orbiting=false;
    drag_button=0;
}
bool center_tick(long t) {
    return t>=next_paint && (ease(page_start,t,FAST_TICKS)<256 ||
        ease(rail_start,t,SLIDE_TICKS)<256 || ease(drawer_start,t,FAST_TICKS)<256 ||
        moving || (twin && (animating || orbiting)));
}
void center_draw(void) {
    frame_time=now();
    next_paint=frame_time+16;
    // Cancel gestures crossing the trust boundary in either direction.
    // Clearing every repaint would also swallow a new, local page click.
    if (client.stale!=stale_view) {
        stale_view=client.stale;
        held=0;
        view.pressed=-1;
        view.focus=-1;
    }
    if (client.stale) confirm_op=0;
    if (!!confirm_op!=dialog_open) {
        dialog_open=!!confirm_op;
        dialog_start=frame_time;
    }
    moving=ease(hover_start,frame_time,FAST_TICKS)<256 ||
           ease(dialog_start,frame_time,FAST_TICKS)<256 ||
           ease(alert_start,frame_time,SLIDE_TICKS)<256 ||
           (screen==POWER && ease(chart_start,frame_time,SLIDE_TICKS)<256) ||
           ease(page_start,frame_time,FAST_TICKS)<256 ||
           ease(rail_start,frame_time,SLIDE_TICKS)<256 || ease(drawer_start,frame_time,FAST_TICKS)<256;
    view.count=0;
    fill((box){0,0,1280,720},CANVAS);
    rail();
    topbar();
    label(232,88,titles[screen],TITLE,TEXT);
    if (screen==HOME && !client.stale && !mall.notice) {
        icon(I_CLOCK,1000,98,MUTED);
        stamp(1030,98,mall.server_time);
        status(1156,98,client.stale ? "Stale":mall.ready ? "Live":"Syncing",client.stale ? WARN:mall.ready ? OK:OFF);
    }
    if (client.stale || mall.notice)
        caption(twin ? 770:672,102,twin ? 460:380,client.stale ? "Cached data   /   Commands disabled":mall.notice,SMALL,WARN);
    if (!mall.ready) {
        label(232,176,"Loading mall records...",BODY,MUTED);
        rounded((box){232,218,200,4},2,EDGE,EDGE,EDGE,256);
        int x=reduced_motion ? 0:frame_time%160;
        rounded((box){232+x,218,40,4},2,HIGHLIGHT,HIGHLIGHT,HIGHLIGHT,256);
        moving|=!reduced_motion;
    }
    else if (screen==HOME && mall.extended) dashboard();
    else if (screen==HOME) overview();
    else if (screen==PEOPLE) admin_view();
    else if (screen==MAP) {
        button(431,87,154,twin ? "2D floor plan":"3D digital twin",MODE3,twin,false);
        if (twin) twin_draw();
        else floor_map();
    }
    else if (editing>=EDIT_SHOP) retail_form();
    else if (screen==ANALYSIS) report_view();
    else if (screen==STOCK) inventory_view();
    else if (screen==POWER) power_view();
    else if (screen==LIGHTS || screen==AUDIO) controller_view();
    else if (enlarged) {
        image(299,144,32,0);
        label(1090,93,"SYNTHETIC",BOLD,HIGHLIGHT);
        button(1090,150,140,"Return",EXPAND,false,false);
    } else
        listing();
    if (drawer) drawer_view();
    unsigned progress=ease(dialog_start,frame_time,FAST_TICKS);
    if (!confirm_op && progress<256)
        rounded((box){390,244,540,200},SHEET_RADIUS,CARD,CARD,EDGE,160*(256-progress)/256);
    if (confirm_op) {
        bool retail=confirm_op>=CREATE_PRODUCT && confirm_op<=ARCHIVE_PRODUCT;
        if (progress<256) {
            int d=6+(256-progress)/16;
            rounded((box){390-d,244-d,540+2*d,200+2*d},24,INK,INK,ACCENT,(256-progress)/2);
        }
        dialog((box){390,244,540,200},retail ? "Confirm inventory change":"Confirm simulated operation",
            retail ? fields[1].text:places[confirm_id].name);
        label(406,324,confirm_op==EXPORT_FRAME ? "Replace Core frame.ppm with the latest image?" :
              confirm_op>=SET_LIGHT ? review:confirm_op==SET_DEVICE ?
              (confirm_value ? "Suspend device reports?":"Resume device reports?") :
              confirm_op==ACK_FAULT ? "Acknowledge incident?" :
              confirm_op==CLOSE_FAULT ? "Resolve cleared incident?" :
              confirm_value ? "Lock this staff door?":"Unlock this staff door?",BODY,TEXT);
        button(406,380,211,"Cancel",CANCEL,false,false);
        button(695,380,211,"Confirm",CONFIRM,true,client.stale);
    }
}
static void activate(unsigned a) {
    if (a>=MODE3 || (twin && a>=FLOOR_ID && a<=FLOOR_ID+place_count)) {
        action3(a);
        return;
    }
    if (a>=RAIL) {
        saved=NULL;
        if (a==APPEARANCE) { midnight=!midnight; built=cache_valid=false; }
        if (a==QUALITY) { performance=!performance; cache_valid=false; }
        if (a==START3) prefer3=!prefer3;
        if (a==ORTHO_PREF) prefer_ortho=!prefer_ortho;
        if (a==SAVE_PREFS) save_preferences();
        if (a==RAIL) { compact=!compact; rail_start=now(); }
        if (a==QUIET) quiet=!quiet;
        if (a==MOTION) reduced_motion=!reduced_motion;
        if (a==CLOSE_DRAWER) drawer=0;
        if (a==OPTIONS || a==ALERTS) {
            drawer=a;
            drawer_start=now();
        }
        if (a>CASE_LINK && a<=CASE_LINK+place_count && permitted(CASES))
            route(CASES,a-CASE_LINK);
        view.focus=view.hover=view.pressed=-1;
        print("Shell panel=%u compact=%u reduced=%u",drawer,compact,reduced_motion);
        return;
    }
    if (a<SCREENS) {
        if (!permitted(a)) return;
        unsigned id=0;
        if (screen==HOME && mall.extended && client.role==TENANT && (a==MAP || a==DIRECTORY))
            for (unsigned j=1;j<=place_count;j++)
                if (places[j].kind==SHOP && places[j].unit==client.shop) id=j;
        route(a,id);
        return;
    }
    if (a==DISMISS) {
        reset_form();
        view.focus=view.hover=-1;
        mall.notice=NULL;
        return;
    }
    if (a==SAVE_FRAME && screen==CAMERAS && selected && (rights(client.role,CCTV)&EXPORT)) {
        confirm_op=EXPORT_FRAME;
        confirm_id=selected;
        confirm_version=mall.devices[selected].version;
        confirm_value=0;
        view.focus=view.hover=-1;
        return;
    }
    if (a>=TEAM_USERS) {
        admin_action(a);
        return;
    }
    if (a>=ITEM_ID) {
        item_focus=a-ITEM_ID;
        move_offset=0;
        return;
    }
    if (a>=NEW_ITEM && a<=EDIT_CONTACT) {
        retail_edit(a);
        return;
    }
    if (a==REVIEW && editing>=EDIT_SHOP) {
        retail_review();
        return;
    }
    switch (a) {
    case REPORT_TYPE: case REPORT_ITEM: report_action(a); return;
    case STOCK_FILTER: stock_filter=(stock_filter+1)%5; offset=item_focus=0; return;
    case NEWER: move_offset-=3; return;
    case OLDER: move_offset+=3; return;
    case PLUS: editing=ADD_STOCK; return;
    case MINUS: editing=REMOVE_STOCK; return;
    case CATEGORY: draft_category=draft_category%5+1; return;
    case SHOP_TOGGLE: shop_open=!shop_open; return;
    }
    if (a>=SLIDER && a<FLOOR_ID) {
        controller_action(a);
        return;
    }
    if (a>=SELECT_ID) {
        if (screen==MAP) offset=0;
        unsigned key=a>=HISTORY_ID ? a:a-SELECT_ID;
        selected=row_id(key);
        grid=false;
        history_id=key>=HISTORY_ID ? row_state(key)->incident:0;
        print("Center select=%u kind=%u zoom=%u",selected,places[selected].kind,zoom);
        return;
    }
    if (a>=FLOOR_ID) {
        level=a-FLOOR_ID;
        selected=offset=dx=dy=0;
        zoom=1;
        print("Center floor=%u",level);
        return;
    }
    switch (a) {
    case RANGE: chart_start=now(); offset=0; span=(span+1)%3; break;
    case STYLE: chart_start=now(); bars=!bars; break;
    case SIGNOUT: sign_out(); break;
    case GRID: grid=!grid; offset=0; break;
    case PREV: member=0; offset-=grid ? TILES:ROWS; selected=0; break;
    case NEXT: member=0; offset+=grid ? TILES:ROWS; selected=0; break;
    case LEVEL: report_device=0; level=next_kind(level,FLOOR,0); zone=offset=selected=0; break;
    case REGION:
        report_device=0;
        if (!level)
            level=next_kind(0,FLOOR,0);
        zone=next_kind(zone,ZONE,level);
        offset=selected=0;
        break;
    case FILTER:
        if (screen==MAP && mall.extended) {
            do filter=(filter+1)%8;
            while ((filter==2 && !permitted(CAMERAS)) || (filter==3 && !permitted(ACCESS)) ||
                (filter==4 && !permitted(POWER)) || (filter==5 && !permitted(LIGHTS)) ||
                (filter==6 && !permitted(AUDIO)) || (filter==7 && !permitted(CASES)));
            offset=selected=0;
            print("Map layer=%u",filter);
            break;
        }
        filter=(filter+1)%(screen==DIRECTORY || screen==STOCK ? 6:screen==ACCESS ? 7:screen==CAMERAS ? 5:4);
        offset=selected=0;
        break;
    case SEVERITY: severity=(severity+1)%3; offset=selected=0; break;
    case ZONE_PAGE: offset=offset ? 0:5; break;
    case MAGNIFY: zoom=3-zoom; dx=dy=0; break;
    case WEST: if (dx>0) dx-=175; break;
    case EAST: if (dx<700) dx+=175; break;
    case NORTH: if (dy>0) dy-=100; break;
    case SOUTH: if (dy<400) dy+=100; break;
    case DETAILS: route(places[selected].kind==LIGHT ? LIGHTS:places[selected].kind==SPEAKER ? AUDIO:
                        places[selected].kind==METER ? POWER:places[selected].kind==CAMERA ? CAMERAS:
                        places[selected].kind==DOOR ? ACCESS:DIRECTORY,selected); break;
    case LOCATE: route(MAP,selected); break;
    case RELATED:
        if (screen==CASES)
            history_device=selected=0;
        else {
            unsigned id=selected;
            route(CASES,id);
            history_device=id;
        }
        break;
    case REGISTRY:
    case APPLY:
        confirm_id=selected;
        confirm_version=mall.devices[selected].version;
        confirm_op=screen==ACCESS ? SET_LOCK:mall.devices[selected].stage==RAISED ? ACK_FAULT:CLOSE_FAULT;
        confirm_value=screen==ACCESS && !(mall.devices[selected].bits&LOCKED_BIT);
        if (a==REGISTRY) {
            confirm_op=SET_DEVICE;
            confirm_value=!mall.devices[selected].suspended;
        }
        print("Center confirmation device=%u op=%u",selected,confirm_op);
        view.focus=view.hover=-1;
        break;
    case CONFIRM:
        if (confirm_op>=SET_LIGHT && confirm_op!=EXPORT_FRAME) {
            send_change(proposal);
            reset_form();
            // Retain the applied draft while the command travels to the
            // endpoint. The current level column is still telemetry only.
            if (confirm_op==SET_LIGHT) light_focus=selected;
        } else change_device(confirm_id,confirm_version,confirm_op,confirm_value);
        if (confirm_op==CREATE_PRODUCT) {
            stock_filter=filter=offset=item_focus=0;
            clear(&search);
        }
        view.focus=view.hover=-1;
        confirm_op=0;
        break;
    case CANCEL: confirm_op=0; break;
    case EXPAND: enlarged=!enlarged; break;
    }
}
bool center_event(struct event e) {
    if (menu3) {
        if ((e.type==KEY && e.ch==27) || (e.type==POINTER && (e.buttons&1) &&
            !(view.buttons&1) && (e.x<1004 || e.x>=1254 || e.y<195 || e.y>=209u+44u*view.count))) {
            layer_menu(false);
            view.buttons=e.type==POINTER ? e.buttons:0;
            return true;
        }
    } else if (twin && !drawer && !confirm_op && gesture3(e)) return true;
    if (drawer && e.type==KEY && e.ch==27) { activate(CLOSE_DRAWER); return true; }
    if (e.type==KEY && e.ch==27) {
        if (confirm_op)
            confirm_op=0;
        else if (editing) activate(DISMISS);
        else if (enlarged)
            enlarged=false;
        else
            sign_out();
        return true;
    }
    if (!confirm_op && !editing && ((e.type==POINTER && e.code) ||
        (e.type==KEY && e.down && (e.code==201 || e.code==209)))) {
        bool down=e.type==POINTER ? e.code==WHEEL_DOWN:e.code==209;
        bool movements=screen==STOCK && e.type==POINTER && e.x>=900 && e.y>=450;
        unsigned desired=movements ? down ? OLDER:NEWER:down ? NEXT:PREV;
        for (int j=0;j<view.count;j++)
            if (actions[j]==desired && !controls[j].disabled) {
                activate(desired);
                view.focus=view.hover=-1;
                print("Center scroll page=%u offset=%u moves=%u",screen,offset,move_offset);
                return true;
            }
        return false;
    }
    int old=view.hover;
    unsigned buttons=view.buttons;
    int i=dispatch(&view,e);
    if (old!=view.hover) hover_start=now();
    if (e.type==POINTER && !(buttons&1) && (e.buttons&1))
        held=view.pressed>=0 ? actions[view.pressed]+1:0;
    if (e.type==POINTER && (e.buttons&1) && held==SLIDER+1)
        level_draft=e.x<=702 ? 0:e.x>=1202 ? 100:(e.x-702+2)/5;
    if (view.focus>=0 && view.focus<view.count) {
        unsigned action=actions[view.focus];
        if (action>=INPUT_ID && action<INPUT_ID+6)
            fields[action-INPUT_ID]=controls[view.focus];
        if (action==SLIDER && e.type==KEY && e.down && !controls[view.focus].disabled) {
            if (e.code==203 && level_draft) --level_draft;
            if (e.code==205 && level_draft<100) ++level_draft;
        }
    }
    if (view.focus>=0 && view.focus<view.count && actions[view.focus]==SEARCH) {
        struct control *c=controls+view.focus;
        if (strcmp(search.text,c->text)) {
            offset=selected=0;
            if (twin) watch_camera(0,0);
            print("Center search length=%u",c->length);
        }
        search=*c;
    }
    if (i>=0 && (e.type==KEY || held==actions[i]+1))
        activate(actions[i]);
    return e.type==KEY || old!=view.hover || buttons!=view.buttons || view.pressed>=0;
}
