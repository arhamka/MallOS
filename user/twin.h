// Native plan viewer. All positions are in plan units, heights in the same scale.
#include "scene_buffer.h"
enum {
    MODE3=1600, ALL3, RESET3, PROJ3, OUT3, IN3, SPREAD3, LESS3, MORE3, LAYER3,
    YAW3, TILT3, LEFT3, RIGHT3, UP3, DOWN3, NEXT3, CASE3, ORBIT3, MENU3, CHOOSE3,
    VX=226,VY=199
};
static const char *const layers3[]={"All layers","Shops","Cameras","Doors","Energy","Lighting","PA","Open incidents"};
static bool twin,dragged,menu3;
static int anchor_x,anchor_y,drag_button;
static struct pose { int yaw,tilt,scale,x,y,gap; } pose,target,origin,grab;
static bool ortho,animating,orbiting;
static long orbit_start;
static int initial_yaw;
static unsigned rotations,render_ticks,max_ticks;
static long tween;
static struct viewport viewport;
static int clamp3(int n,int a,int b) { return n<a ? a:n>b ? b:n; }
static void motion3(bool direct) {
    if (target.yaw>720 || target.yaw< -720) {
        int offset=target.yaw/360*360;
        target.yaw-=offset; pose.yaw-=offset;
    }
    target.tilt=clamp3(target.tilt,12,86);
    target.scale=clamp3(target.scale,18,300);
    target.x=clamp3(target.x,-800,800);
    target.y=clamp3(target.y,-600,600);
    target.gap=clamp3(target.gap,56,300);
    origin=pose;
    tween=now();
    animating=!direct && !reduced_motion;
    if (!animating) pose=target;
}
static void fit3(bool direct) {
    target=(struct pose){-26,level ? 48:28,level ? 73:57,0,0,56};
    motion3(direct);
}
static int between(int a,int b,int fraction) { return a+(b-a)*fraction/256; }
static void advance3(void) {
    if (orbiting) {
        long elapsed=frame_time-orbit_start;
        pose.yaw=target.yaw=initial_yaw+(int)(elapsed*360/4000)%360;
        if (elapsed>=4000) {
            orbiting=false;
            pose.yaw=target.yaw=initial_yaw;
            print("Orbit end frames=%u elapsed=%u render=%u max=%u performance=%u",rotations,
                  (unsigned)elapsed,render_ticks,max_ticks,performance);
        }
        return;
    }
    if (!animating) return;
    int t=ease(tween,frame_time,SLIDE_TICKS);
    pose=(struct pose){between(origin.yaw,target.yaw,t),between(origin.tilt,target.tilt,t),
        between(origin.scale,target.scale,t),between(origin.x,target.x,t),
        between(origin.y,target.y,t),between(origin.gap,target.gap,t)};
    animating=t<256;
}
// Cache architectural solids by plan id. Material overlays are resolved per frame.
struct solid { struct point3 p,size; unsigned id,floor; color ink; };
static struct solid solids[1800];
static unsigned solid_count,floors[MAX_PLACES+1],floor_count;
static bool built,valid_scene,cache_valid;
static void add3(unsigned id,int x,int y,int z,int w,int h,int d,color ink) {
    if (solid_count>=sizeof(solids)/sizeof(*solids) || !id || id>place_count) {
        valid_scene=false;
        return;
    }
    if (w<1 || h<1 || d<1) return;
    unsigned floor=places[id].kind==FLOOR ? id:places[id].floor;
    solids[solid_count++]=(struct solid){{x-350,y-200,z},{w,h,d},id,floor,ink};
}
static void build3(void) {
    built=true;
    cache_valid=false;
    valid_scene=true;
    solid_count=floor_count=0;
    memset(floors,0,sizeof(floors));
    for (unsigned id=1;id<=place_count;id++) {
        const struct place *p=places+id;
        int x=p->x,y=p->y,w=p->w,h=p->h;
        if (!p->kind || p->kind==MALL) continue;
        if (x+w>PLAN_WIDTH || y+h>PLAN_HEIGHT || !w || !h) { valid_scene=false; break; }
        if (p->kind==FLOOR) {
            floors[id]=++floor_count;
            add3(id,-5,-5,-12,w+10,h+10,12,theme(0x73747b,0x577794));
            add3(id,-5,-5,-7,w+10,h+10,3,theme(0xd5d3ce,0x71ede6));
            add3(id,0,0,0,w,4,14,theme(0xbfc0c6,0x96aec2));
            add3(id,0,h-4,0,w,4,14,theme(0xbfc0c6,0x96aec2));
            add3(id,0,0,0,4,h,14,theme(0xbfc0c6,0x96aec2));
            add3(id,w-4,0,0,4,h/3,14,theme(0xbfc0c6,0x96aec2));
            add3(id,w-4,2*h/3,0,4,h/3,14,theme(0xbfc0c6,0x96aec2));
            continue;
        }
        if (p->floor>=id || !floors[p->floor]) { valid_scene=false; break; }
        if (p->kind==ZONE) {
            add3(id,x,y,0,w,h,2,h==42 ? theme(0xaaa9a6,0x668ba5):theme(0x606067,0x3c5974));
            if (h==42) {
                add3(id,x,y,2,w,2,1,theme(0xd6d4cd,0x8fcadc));
                add3(id,x,y+h-2,2,w,2,1,theme(0xd6d4cd,0x8fcadc));
            } else if (h==114 && floors[p->floor]==1) {
                for (int j=10;j+24<w;j+=30)
                    add3(id,x+j,y+14,2,2,h-28,1,theme(0x86868e,0x7692a3));
            } else if (w==156) {
                add3(id,x,y,2,w,5,21,theme(0xb5b4bb,0x7e9cad));
                add3(id,x,y+h-5,2,w,5,21,theme(0xb5b4bb,0x7e9cad));
                add3(id,x+20,y+15,2,28,h-30,8,theme(0x839e8f,0x589995));
            } else if (w==340) {
                add3(id,x+20,y+6,2,w-40,h-12,2,theme(0x505056,0x274860));
                for (int j=0;j<8;j++) add3(id,x+32+8*j,y+18,4,8,32,3+3*j,theme(0xe9e6df,0xb4ceda));
                for (int j=0;j<4;j++) add3(id,x+140+42*j,y+25,4,18,18,10,theme(0x84aa90,0x5cbba4));
            }
        } else if (p->kind==SHOP) {
            const color palette[]={theme(0xa19ab6,0x85a5ca),theme(0xa6afbd,0x8798dc),theme(0x8eafa6,0x54beba),theme(0xd3b699,0xd9ab7e),theme(0x9caeba,0x69abd9),theme(0xc89991,0xe29299)};
            color tint=palette[p->category<=5 ? p->category:0];
            int back=y<200 ? y:y+h-5;
            add3(id,x,y,2,w,h,4,blend(tint,TEXT,55));
            add3(id,x,back,6,w,5,29,tint);
            add3(id,x,y,6,5,h,25,tint);
            add3(id,x+w-5,y,6,5,h,25,tint);
            add3(id,x+16,y+20,6,w/2,12,9,blend(tint,TEXT,96));
            add3(id,x+12,back,35,w-24,5,2,theme(0xeae7e1,0xc7e4fc));
            int front=y<200 ? y+h-4:y;
            add3(id,x,front,6,w/3,4,13,theme(0xb1c4cc,0x83cadd));
            add3(id,x+w*2/3,front,6,w/3,4,13,theme(0xb1c4cc,0x83cadd));
        }
    }
    valid_scene&=floor_count==4;
    print("Twin geometry floors=%u solids=%u",floor_count,solid_count);
}
static int altitude(unsigned id) {
    return level ? 0:((int)floors[id]*2-(int)floor_count-1)*pose.gap/2;
}
static bool incident3(unsigned id) {
    unsigned stage=mall.devices[id].stage;
    return stage==RAISED || stage==ASSIGNED;
}
static bool visible3(unsigned id) {
    const struct place *p=places+id;
    return p->kind>=CAMERA && (!level || p->floor==level) && match(id) &&
           (!filter || (filter==7 ? incident3(id):filter+3==p->kind));
}
static color area3(unsigned id) {
    const struct place *p=places+id;
    const struct state *s=mall.devices+id;
    if (client.stale || s->health!=FRESH) return OFF;
    if (p->kind==LIGHT) return blend(theme(0x343237,0x203045),theme(0xffd98e,0xffdc8b),clamp3(s->bits,0,100)*256/100);
    if (id<=BASE_PLACES || id>EXTENDED_PLACES || p->kind!=METER) return OFF;
    unsigned k=(id-BASE_PLACES-1)/3;
    if (!(mall.power.mask&(1u<<k))) return OFF;
    unsigned watts=mall.power.power[k].watts;
    return watts>=p->unit ? RED:watts>=p->category ? WARN:theme(0x6fc6a6,0x39b6af);
}
static unsigned frame_count;
static int divisor=1;
static bool slow3;
static long frame_begin;
// Only material, selection or transform changes invalidate the scene.
// Text panels and video still update on every incoming client refresh.
static bool changed3(void) {
    static struct pose previous;
    static unsigned last_floor,last_layer,last_selection;
    static bool last_ortho,last_stale;
    static unsigned state[MAX_PLACES+1];
    static char query[65];
    bool dirty=!cache_valid || memcmp(&previous,&pose,sizeof(pose)) ||
        last_floor!=level || last_layer!=filter || last_selection!=selected ||
        last_ortho!=ortho || last_stale!=client.stale || strcmp(query,search.text);
    for (unsigned i=1;i<=place_count;i++) {
        const struct place *p=places+i;
        if (p->kind<CAMERA) continue;
        const struct state *s=mall.devices+i;
        unsigned value=s->stage*16+s->health+4*critical(s);
        if ((filter==4 && p->kind==METER) || (filter==5 && p->kind==LIGHT))
            value|=area3(i)<<8;
        dirty|=state[i]!=value;
        state[i]=value;
    }
    cache_valid=true;
    previous=pose;
    last_floor=level;
    last_layer=filter;
    last_selection=selected;
    last_ortho=ortho;
    last_stale=client.stale;
    memcpy(query,search.text,sizeof(query));
    return dirty;
}
static void render3(void) {
    // Motion uses the same allocated color/depth/id buffers. Restore
    // native detail on release, including the final frame of an orbit.
    int d=(orbiting || animating || (drag_button && dragged)) &&
          (performance || (profile==1 && slow3)) ? 2:1;
    if (d!=divisor) cache_valid=false;
    divisor=d;
    if (!changed3()) return;
    int w=VW/d,h=VH/d;
    struct camera3 camera={pose.yaw,pose.tilt,pose.scale,pose.x,pose.y,ortho};
    if (!begin3(&viewport,(struct surface){scene,w,h},(box){0,0,w,h},samples,PIXELS3,camera)) return;
    if (d==2) half_scale3(&viewport);
    for (int j=0;j<h;j++) {
        color c=blend(theme(0x29292d,0x172b43),theme(0x17171a,0x0c1525),256*j/h);
        color *row=scene+j*w;
        for (int i=0;i<w;i++) row[i]=c;
        if (!(j%23)) for (int i=0;i<w;i+=23) row[i]=theme(0x404046,0x2a455f);
    }
    color zones[MAX_PLACES+1]={0};
    for (unsigned i=1;i<=place_count;i++)
        if ((filter==4 || filter==5) && visible3(i) && places[i].zone<=place_count)
            zones[places[i].zone]=area3(i);
    for (unsigned i=0;i<solid_count;i++) {
        const struct solid *s=solids+i;
        if (level && s->floor!=level) continue;
        if (performance && (s->size.x<=2 || (s->size.z<=3 && s->p.z!=0) ||
            (places[s->id].kind==SHOP && s->size.y==12))) continue;
        struct point3 p=s->p;
        p.z+=altitude(s->floor);
        color ink=zones[s->id] ? zones[s->id]:s->ink;
        if (search.length && places[s->id].kind==SHOP && match(s->id)) ink=WARN;
        if (s->id==selected) ink=theme(0x60afff,HIGHLIGHT);
        block3(&viewport,p,s->size,ink,s->id);
    }
    const color inks[]={0x7eb6ff,0xd4c5ff,0x4be1bb,0xf5d680,0xfe97c9};
    for (unsigned i=1;i<=place_count;i++) {
        if (!visible3(i)) continue;
        const struct place *p=places+i;
        const struct state *s=mall.devices+i;
        bool alarm=incident3(i);
        color c=client.stale || s->health!=FRESH ? OFF:alarm ? critical(s) ? RED:WARN:
                filter==4 || filter==5 ? area3(i):inks[p->kind-CAMERA];
        struct point3 at={p->x-350,p->y-200,altitude(p->floor)+17};
        marker3(&viewport,at,(i==selected ? 12:alarm ? 10:level ? 8:6)/d,c,i==selected ? TEXT:INK,i);
        marker3(&viewport,at,(3+d-1)/d,INK,INK,i);
    }
    if (!frame_count) frame_begin=now();
    frame_count++;
    if (frame_count%30==0)
        print("Twin frames=%u elapsed=%u triangles=%u",frame_count,(unsigned)(now()-frame_begin),viewport.triangles);
}
static void blit3(void) {
    long start=now();
    unsigned before=frame_count;
    render3();
    if (orbiting && frame_count!=before) {
        unsigned cost=now()-start;
        rotations++;
        render_ticks+=cost;
        if (cost>max_ticks) max_ticks=cost;
    }
    for (int y=0;y<VH;y++) {
        color *dst=canvas.pixels+(VY+y)*canvas.w+VX;
        if (divisor==1) memcpy(dst,scene+y*VW,VW*sizeof(color));
        else {
            color *src=scene+(y/2)*(VW/2);
            for (int x=0;x<VW;x+=2) dst[x]=dst[x+1]=src[x/2];
        }
    }
    border((box){VX,VY,VW,VH},EDGE);
}
// Only the camera moved. All data, input, menu and view changes still
// invalidate the full composition. The HD scaler needs a full source.
bool center_orbit(long t,box *damage) {
    if (canvas.w!=1280 || canvas.h!=720 || !twin || !orbiting || moving ||
        drawer || menu3 || confirm_op || t-orbit_start>=4000) return false;
    frame_time=t;
    next_paint=t+16;
    advance3();
    blit3();
    *damage=(box){VX,VY,VW,VH};
    if (rotations>=8 && render_ticks>rotations*11) slow3=true;
    return true;
}
static void details3(void) {
    int x=986;
    char buf[48];
    panel((box){965,VY,280,VH},PANEL,EDGE);
    if (!selected) {
        label(x,219,"Digital twin",METRIC,TEXT);
        label(x,267,"Drag to orbit and tilt",BODY,HIGHLIGHT);
        label(x,294,"Right drag to pan",BODY,MUTED);
        label(x,321,"Scroll to zoom",BODY,MUTED);
        label(x,348,"Select a surface or pin",BODY,MUTED);
        unsigned count=0,alerts=0,total=0,meters=0;
        for (unsigned i=1;i<=place_count;i++) {
            if (!visible3(i)) continue;
            count++;
            alerts+=incident3(i);
            if (places[i].kind==METER && i>BASE_PLACES && i<=EXTENDED_PLACES &&
                mall.devices[i].health==FRESH && !client.stale) {
                unsigned k=(i-BASE_PLACES-1)/3;
                if (mall.power.mask&(1u<<k)) { total+=mall.power.power[k].watts; meters++; }
            }
        }
        label(x,402,number(buf,"Matching devices    ",count),MEDIUM,TEXT);
        label(x,433,number(buf,"Open cases    ",alerts),MEDIUM,alerts ? WARN:TEXT);
        if (meters) {
            label(x,478,"Reporting meters",SMALL,MUTED);
            label(x,505,fixed3(buf,total," kW"),METRIC,HIGHLIGHT);
        }
        label(x,563,client.stale ? "Cached data":"Simulated site",SMALL,MUTED);
        return;
    }
    const struct place *p=places+selected;
    const struct state *s=mall.devices+selected;
    caption(x,217,234,p->name,METRIC,TEXT);
    label(x,258,number(buf,"Plan ID   #",selected),SMALL,HIGHLIGHT);
    if (p->floor) caption(x,289,236,places[p->floor].name,BODY,MUTED);
    if (p->zone) caption(x,317,236,places[p->zone].name,BODY,MUTED);
    if (p->kind>=CAMERA) {
        status(x,348,client.stale ? "Stale":condition(s),client.stale ? WARN:tone(s));
        label(x+150,348,client.stale ? "Last known":health[s->health],SMALL,MUTED);
        if (p->kind==CAMERA && permitted(CAMERAS))
            image(x,382,8,0);
        if (p->kind==METER && selected>BASE_PLACES && selected<=EXTENDED_PLACES) {
            unsigned k=(selected-BASE_PLACES-1)/3;
            struct reading *r=mall.power.power+k;
            if (!client.stale && s->health==FRESH && (mall.power.mask&(1u<<k))) {
                label(x,393,fixed3(buf,r->watts," kW"),METRIC,HIGHLIGHT);
                label(x,443,fixed3(buf,r->total/3600000," kWh"),BODY,TEXT);
            } else label(x,403,"Reading unavailable",BODY,MUTED);
        }
        if (p->kind==LIGHT && s->health==FRESH && !client.stale)
            label(x,410,number(buf,"Level %    ",s->bits),METRIC,HIGHLIGHT);
        if (incident3(selected) && permitted(CASES))
            button(x,511,236,critical(s) ? "Critical incident":"View incident",CASE3,false,false);
    }
    if (p->kind==SHOP) {
        label(x,371,number(buf,"Unit   ",p->unit),BODY,TEXT);
        label(x,410,categories[p->category],BODY,HIGHLIGHT);
        if (mall.extended) status(x,450,mall.shops[selected].open ? "Open":"Closed",mall.shops[selected].open ? OK:OFF);
    }
    if (p->kind>=SHOP) button(x,558,236,"Open details",DETAILS,true,false);
    else button(x,558,236,"Isolate floor",FLOOR_ID+(p->kind==FLOOR ? selected:p->floor),true,false);
}
static bool layer_allowed(unsigned layer) {
    static const unsigned pages[]={MAP,MAP,CAMERAS,ACCESS,POWER,LIGHTS,AUDIO,CASES};
    return layer<8 && (layer<2 || permitted(pages[layer]));
}
static void layer_menu(bool open) {
    menu3=open;
    view.focus=view.pressed=view.hover=-1;
    view.count=held=drag_button=0;
}
static void twin_draw(void) {
    if (!built) build3();
    if (!valid_scene || !allocate3()) {
        orbiting=animating=false;
        label(232,180,"3D unavailable. Switch to the 2D plan.",BODY,WARN);
        return;
    }
    button(600,87,150,orbiting ? "Stop orbit":"Orbit 360",ORBIT3,orbiting,false);
    advance3();
    button(226,150,78,"All",ALL3,!level,false);
    int x=312;
    for (unsigned i=1;i<=place_count;i++)
        if (places[i].kind==FLOOR) {
            button(x,150,108,places[i].name,FLOOR_ID+i,i==level,false);
            x+=116;
        }
    find_box(782,150,224);
    button(1016,150,180,layers3[filter],LAYER3,filter,false);
    glyph_button(1204,150,menu3 ? I_UP:I_DOWN,MENU3);
    blit3();
    details3();
    button(226,618,104,"Reset",RESET3,false,false);
    button(338,618,124,ortho ? "Ortho":"Perspective",PROJ3,ortho,false);
    button(470,618,116,target.gap>56 ? "Assemble":"Explode",SPREAD3,target.gap>56,level!=0);
    button(594,618,68,"Gap -",LESS3,false,level || target.gap==56);
    button(670,618,68,"Gap +",MORE3,false,level || target.gap>=300);
    const enum symbol icons[]={I_MINUS,I_PLUS,I_ROTATE,I_UP,I_LEFT,I_RIGHT,I_UP,I_DOWN};
    const unsigned acts[]={OUT3,IN3,YAW3,TILT3,LEFT3,RIGHT3,UP3,DOWN3};
    for (int j=0;j<8;j++) glyph_button(753+45*j,618,icons[j],acts[j]);
    button(1118,618,124,"Next match",NEXT3,false,false);
    const char *legend=filter==4 ? "Demand   /   Mint  normal      Amber  warning      Red  abnormal      Grey  unavailable     /     Common areas only":
        filter==5 ? "Lighting   /   Dark  off      Gold  confirmed brightness      Grey  unavailable":
        "Blue  CCTV     Lilac  door     Mint  meter     Gold  light     Pink  PA       /       Amber  warning     Red  critical     Grey  unavailable";
    const char *const hints[]={"Zoom out","Zoom in","Rotate 30 degrees","Tilt camera",
                              "Pan left","Pan right","Pan up","Pan down"};
    int hot=view.hover>=0 ? view.hover:view.focus;
    if (!menu3 && hot>=0 && hot<view.count) {
        for (int i=0;i<8;i++) if (actions[hot]==acts[i]) legend=hints[i];
        if (actions[hot]==MENU3) legend="Choose a map layer";
    }
    caption(230,673,1010,legend,SMALL,MUTED);
    if (menu3) {
        // Only the popup participates in hit testing and keyboard traversal.
        view.count=0;
        int rows=0;
        for (unsigned i=0;i<8;i++) rows+=layer_allowed(i);
        rounded((box){1004,195,250,rows*44+14},SHEET_RADIUS,INK,CANVAS,ACCENT,256);
        for (unsigned i=0;i<8;i++)
            if (layer_allowed(i)) button(1016,205+44*view.count,226,layers3[i],CHOOSE3+i,i==filter,false);
    }
}
static void select3(unsigned id) {
    if (id>place_count) return;
    selected=id;
    watch_camera(0,id && places[id].kind==CAMERA && permitted(CAMERAS) ? id:0);
    print("Twin pick=%u kind=%u",id,places[id].kind);
}
static void action3(unsigned a) {
    if (a==ORBIT3 && !orbiting) {
        orbiting=true;
        animating=false;
        cache_valid=false;
        target=pose;
        initial_yaw=pose.yaw%360;
        rotations=render_ticks=max_ticks=0;
        slow3=false;
        orbit_start=now();
        PRINT("Orbit begin");
        return;
    }
    orbiting=false;
    if (a==MODE3) {
        twin=!twin;
        drag_button=0;
        if (twin) {
            ortho=prefer_ortho;
            level=0;
            filter=0;
            fit3(true);
            frame_count=0;
            select3(selected);
        } else {
            watch_camera(0,0);
            if (selected && places[selected].kind==FLOOR) { level=selected; selected=0; }
            if (!level) level=selected ? places[selected].floor:next_kind(0,FLOOR,0);
            filter=offset=0;
        }
        print("Twin mode=%u",twin);
        return;
    }
    if (a==CASE3 && selected && permitted(CASES)) { route(CASES,selected); return; }
    if (a==MENU3) { layer_menu(!menu3); return; }
    if (a==LAYER3 || (menu3 && a>=CHOOSE3 && layer_allowed(a-CHOOSE3))) {
        if (a==LAYER3) {
            do filter=(filter+1)%8; while (!layer_allowed(filter));
        } else {
            filter=a-CHOOSE3;
            layer_menu(false);
        }
        select3(0);
        print("Twin layer=%u",filter);
        return;
    }
    if (a==NEXT3) {
        for (unsigned j=1;j<=place_count;j++) {
            unsigned id=(selected+j-1)%place_count+1;
            struct place *p=places+id;
            if (visible3(id) || (p->kind==SHOP && filter<=1 && match(id) && (!level || level==p->floor))) {
                select3(id);
                break;
            }
        }
        return;
    }
    if (a==ALL3 || (a>=FLOOR_ID && a<=FLOOR_ID+place_count)) {
        level=a==ALL3 ? 0:a-FLOOR_ID;
        if (selected && level && places[selected].floor!=level) select3(0);
        fit3(false);
    }
    if (a==RESET3) { ortho=false; fit3(false); }
    if (a==PROJ3) ortho=!ortho;
    if (a==SPREAD3) {
        target.gap=target.gap>56 ? 56:152;
        target.scale=target.gap==56 ? 57:44;
    }
    if (a==LESS3) target.gap-=32;
    if (a==MORE3) target.gap+=32;
    if (a==OUT3) target.scale-=9;
    if (a==IN3) target.scale+=9;
    if (a==YAW3) target.yaw+=30;
    if (a==TILT3) target.tilt=target.tilt>=75 ? 15:target.tilt+15;
    if (a==LEFT3) target.x-=36;
    if (a==RIGHT3) target.x+=36;
    if (a==UP3) target.y-=36;
    if (a==DOWN3) target.y+=36;
    motion3(false);
    print("Twin camera floor=%u gap=%u scale=%u ortho=%u",level,target.gap,target.scale,ortho);
}
static bool gesture3(struct event e) {
    if (e.type!=POINTER || !samples || !valid_scene) return false;
    int x=e.x,y=e.y;
    bool inside=x>=VX && x<VX+VW && y>=VY && y<VY+VH;
    if (!drag_button) {
        if (!inside || view.pressed>=0 || view.buttons) return false;
        if (e.code) { action3(e.code==WHEEL_UP ? IN3:OUT3); return true; }
        if (!(e.buttons&7)) return false;
        orbiting=false;
        drag_button=e.buttons&1 ? 1:e.buttons&6;
        dragged=false;
        anchor_x=x; anchor_y=y;
        grab=pose;
        return true;
    }
    int a=x-anchor_x,b=y-anchor_y;
    dragged|=a*a+b*b>=16;
    if (dragged) {
        target=grab;
        if (drag_button==1) { target.yaw=(grab.yaw+a/2)%360; target.tilt-=b/3; }
        else { target.x+=a; target.y+=b; }
        motion3(true);
    }
    if (!(e.buttons&drag_button)) {
        if (dragged) print("Twin drag=%u yaw=%u tilt=%u x=%u y=%u",drag_button,
                           (pose.yaw+360)%360,pose.tilt,pose.x+800,pose.y+600);
        else if (drag_button==1 && inside) select3(pick3(&viewport,(x-VX)/divisor,(y-VY)/divisor));
        drag_button=0;
    }
    return true;
}
