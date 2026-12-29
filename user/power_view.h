// Native Command Center power view. The fixed-point unit here is one
// watt for kW and one watt-hour for kWh, never an instantaneous sum in kWh.
static const char *fixed3(char *buf,uint64_t value,const char *unit) {
    char *p=decimal(buf,value/1000);
    *p++='.';
    *p++='0'+value/100%10;
    *p++='0'+value/10%10;
    *p++='0'+value%10;
    memcpy(p,unit,strlen(unit)+1);
    return buf;
}
static void metric(int x,int y,int w,const char *title,const char *value,color ink) {
    panel((box){x,y,w,80},CARD,EDGE);
    label(x+14,y+10,title,SMALL,MUTED);
    label(x+14,y+37,value,BOLD,ink);
}
static const unsigned seconds[]={60,600,3600};
static const char *const windows[]={"Last minute","Last 10 min","Last hour"};
static bool in_area(unsigned id) {
    return (!level || places[id].floor==level) && (!zone || places[id].zone==zone);
}
static void area_picker(void) {
    button(232,147,170,level ? places[level].name:"All floors",LEVEL,level,false);
    button(412,147,212,zone ? places[zone].name:"All zones",REGION,zone,false);
}
#include "report_math.h"
static void aggregate(struct trend *t,unsigned focus) {
    unsigned mask=0;
    for (unsigned i=0;i<AREAS;i++) {
        unsigned id=BASE_PLACES+1+3*i;
        if (in_area(id) && (!focus || focus==id)) mask|=1u<<i;
    }
    measure_trend(t,&mall,mask,seconds[span]);
}
static void chart(const struct trend *t,int x,int y,int width,int h) {
    char buf[48];
    unsigned scale=(t->peak/2000+1)*2000;
    for (int i=0;i<=2;i++) {
        int yy=y+h*i/2;
        line(x,yy,x+width,yy,EDGE);
        label(x-48,yy-9,number(buf,"",scale*(2-i)/2000),SMALL,MUTED);
    }
    label(x-48,y-29,"kW",SMALL,HIGHLIGHT);
    if (!t->points) {
        label(x+55,y+h/2-30,t->gaps ? "Incomplete meter coverage":"No stored readings yet",BODY,MUTED);
        return;
    }
    unsigned start=t->times[0],end=t->times[t->points-1];
    int previous_x=x,previous_y=y+h;
    for (unsigned i=0;i<t->points;i++) {
        unsigned at=t->times[i];
        if (at<start || at>end) continue;
        int px=start==end ? x+width/2:x+5+(at-start)*(width-10)/(end-start);
        int py=y+h-(uint64_t)t->values[i]*h/scale;
        if (px>x+width*(int)ease(chart_start,frame_time,SLIDE_TICKS)/256) continue;
        int size=t->points<30 ? 8:2;
        if (bars) rounded((box){px-size/2,py,size,y+h-py+1},4,HIGHLIGHT,ACCENT,ACCENT,256);
        else {
            if (i && at-t->times[i-1]<=15) line(previous_x,previous_y,px,py,ACCENT);
            rounded((box){px-3,py-3,7,7},3,HIGHLIGHT,HIGHLIGHT,HIGHLIGHT,256);
        }
        previous_x=px;
        previous_y=py;
    }
    stamp(x,y+h+10,start);
    stamp(x+width-126,y+h+10,end);
}
static void power_view(void) {
    char buf[48],num[32];
    struct trend t={0};
    area_picker();
    button(634,147,166,windows[span],RANGE,true,false);
    button(810,147,146,bars ? "Bar chart":"Line chart",STYLE,false,false);
    button(966,147,269,"Incidents",RELATED,false,!selected);
    aggregate(&t,0);
    metric(232,200,242,"NOW  /  ONLINE ONLY",t.online ? fixed3(buf,t.live," kW"):"No signal",HIGHLIGHT);
    metric(484,200,249,t.gaps ? "ENERGY  /  PARTIAL":"STORED ENERGY",t.points || t.integral ?
        fixed3(buf,t.integral/3600000," kWh"):"No samples",t.gaps ? WARN:TEXT);
    metric(743,200,241,"SAMPLED PEAK",t.points ? fixed3(buf,t.peak," kW"):"No samples",TEXT);
    char *end=decimal(num,t.online);
    memcpy(end," / ",3);
    decimal(end+3,t.total);
    metric(994,200,241,"METERS ONLINE",num,t.online==t.total ? OK:WARN);
    panel((box){232,296,413,384},PANEL,EDGE);
    label(248,310,"METER",SMALL,MUTED);
    label(376,310,"POWER",SMALL,MUTED);
    label(494,310,"STATUS",SMALL,MUTED);
    unsigned n=0;
    for (unsigned i=0;i<AREAS;i++) {
        unsigned id=BASE_PLACES+1+3*i;
        if (!in_area(id)) continue;
        if (!selected) selected=id;
        struct state *s=mall.devices+id;
        int y=342+41*n++;
        box b={240,y,397,38};
        bool hot=clickable(b,SELECT_ID+id,false);
        panel(b,id==selected ? ACTIVE:PANEL,hot ? TEXT:id==selected ? ACCENT:PANEL);
        label(248,y+8,places[id].name,SMALL,TEXT);
        label(376,y+8,mall.power.mask&(1u<<i) ? fixed3(buf,mall.power.power[i].watts," kW"):"--",SMALL,HIGHLIGHT);
        status(494,y+8,condition(s),tone(s));
    }
    if (!n) label(250,362,"No meters in this zone",BODY,MUTED);
    panel((box){659,296,576,384},PANEL,EDGE);
    label(680,311,"Demand  /  selected area",BODY,TEXT);
    label(1000,314,number(buf,"Stored points   ",t.points),SMALL,ACCENT);
    chart(&t,733,370,474,110);
    if (!selected) return;
    unsigned i=(selected-BASE_PLACES-1)/3;
    const struct place *p=places+selected;
    line(680,528,1216,528,EDGE);
    label(680,540,p->name,BODY,HIGHLIGHT);
    label(820,543,places[p->floor].name,SMALL,TEXT);
    label(981,543,places[p->zone].name,SMALL,TEXT);
    label(680,578,"Meter total",SMALL,MUTED);
    label(820,578,fixed3(buf,mall.power.power[i].total/3600000," kWh"),SMALL,TEXT);
    stamp(1045,578,mall.devices[selected].reported);
    label(680,614,"Warning",SMALL,MUTED);
    label(820,614,fixed3(buf,p->category," kW"),SMALL,WARN);
    label(680,647,"Abnormal",SMALL,MUTED);
    label(820,647,fixed3(buf,p->unit," kW"),SMALL,RED);
    button(1035,618,177,"Show on map",LOCATE,false,false);
}
