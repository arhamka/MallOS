// Reports are derived from authorized records on the workstation.
// All event and meter windows end at Core UTC. Snapshot reports are current.
enum report_type { SUMMARY, AVAILABILITY, VIDEO_LINKS, DOOR_LOG, CASE_LOG, CONSUMPTION,
    LIGHT_LOG, RULE_LOG, PA_LOG, STATION_LOG, SHOP_TOTAL, SHORTAGES, MOVES, REPORT_COUNT };
static const char *const report_names[]={"Operations","Device availability","CCTV availability",
    "Door activity","Incident history","Energy and peak","Lighting activity","Schedule execution",
    "Announcement history","Station availability","Inventory summary","Low and empty","Stock movements"};
static unsigned report_kind;
static void report_reset(void) {
    report_kind=client.role==TENANT ? SHOP_TOTAL:SUMMARY;
    report_device=0;
}
static bool allowed_report(unsigned kind) {
    if (client.role==TENANT) return kind>=SHOP_TOTAL;
    if (kind>=SHOP_TOTAL) return false;
    if (kind==STATION_LOG) return client.role==ADMIN || client.role==MANAGER;
    if (kind==VIDEO_LINKS || kind==DOOR_LOG) return client.role!=FACILITIES;
    if (kind==CONSUMPTION || kind==LIGHT_LOG || kind==RULE_LOG) return client.role!=SECURITY;
    return true;
}
static bool report_anchor(unsigned id) {
    if (!in_area(id)) return false;
    unsigned k=places[id].kind;
    if (k<CAMERA) return false;
    switch (report_kind) {
    case VIDEO_LINKS: return k==CAMERA;
    case DOOR_LOG: return k==DOOR;
    case CONSUMPTION: return k==METER;
    case LIGHT_LOG: case RULE_LOG: return k==LIGHT;
    case PA_LOG: return k==SPEAKER;
    default: return true;
    }
}
static void report_action(unsigned a) {
    if (a==REPORT_TYPE) {
        do report_kind=(report_kind+1)%REPORT_COUNT; while (!allowed_report(report_kind));
        offset=level=zone=report_device=severity=0;
        print("Report kind=%u",report_kind);
    } else if (a==REPORT_ITEM) {
        do report_device++; while (report_device<=place_count && !report_anchor(report_device));
        if (report_device>place_count) report_device=0;
        offset=0;
    }
}
static void report_bar(int y,const char *title,unsigned v,unsigned total,color ink) {
    char buf[24];
    label(939,y,title,SMALL,MUTED);
    label(1146,y,number(buf,"",v),SMALL,TEXT);
    fill((box){940,y+28,265,12},EDGE);
    if (v && total) fill((box){940,y+28,265*v/total,12},ink);
}
static bool in_window(unsigned time) {
    return within(time,mall.server_time,seconds[span]);
}
static bool activity_match(const struct activity *a) {
    if (!in_window(a->time)) return false;
    if (report_kind==STATION_LOG) return !a->device;
    if ((!a->device && (report_kind!=SUMMARY || level || zone)) ||
        (a->device && !report_anchor(a->device)) || (report_device && report_device!=a->device)) return false;
    if (report_kind==CASE_LOG) {
        if (a->action<INCIDENT_OPEN || a->action>INCIDENT_CLOSE) return false;
        bool high=a->cause&(FORCED_OPEN|SIGNAL_LOSS|EXCESS_LOAD|BAD_READING);
        if (severity && high!=(severity==2)) return false;
    }
    if (report_kind==RULE_LOG)
        return a->action==TIMER_MISSED || (a->action==OUTCOME && a->automatic);
    if (report_kind==PA_LOG)
        return a->action==OUTCOME || (a->action==STATE_CHANGE && a->health==FRESH && a->request);
    return true;
}
static const char *summary_action(const struct activity *a,char *buf) {
    switch (a->action) {
    case ONLINE_EVENT: return "Connected";
    case OFFLINE_EVENT: return "Disconnected";
    case INCIDENT_OPEN: return fault_name(a->cause);
    case INCIDENT_ACK: return "Acknowledged";
    case INCIDENT_CLOSE: return "Resolved";
    case REQUESTED: return "Requested";
    case OUTCOME: return results[a->outcome];
    case DEVICE_POLICY: return a->suspended ? "Suspended":"Resumed";
    case TIMER_EDIT: return "Rule updated";
    case TIMER_MISSED: return "Rule failed";
    default: break;
    }
    if (a->health!=FRESH) return health[a->health];
    if (a->active) return fault_name(a->active);
    switch (places[a->device].kind) {
    case SPEAKER: return a->bits>8 ? "Playing":a->bits ? "Starting":a->request ? "Playback ended":"Idle";
    case LIGHT: return number(buf,"Level %   ",a->bits);
    case DOOR: return a->bits&OPENED ? "Open":a->bits&LOCKED_BIT ? "Locked":"Closed";
    default: return "Reporting";
    }
}
static void report_view(void) {
    bool retail=client.role==TENANT;
    bool snapshot=report_kind==AVAILABILITY || report_kind==VIDEO_LINKS ||
                  report_kind==SHOP_TOTAL || report_kind==SHORTAGES;
    bool geo=!retail && report_kind!=STATION_LOG;
    char buf[48],other[48];
    button(232,148,245,report_names[report_kind],REPORT_TYPE,true,false);
    button(487,148,149,snapshot ? "Current":windows[span],RANGE,false,snapshot);
    if (geo) {
        button(646,148,154,level ? places[level].name:"All floors",LEVEL,level,false);
        button(810,148,203,zone ? places[zone].name:"All zones",REGION,zone,false);
        button(1023,148,212,report_device ? places[report_device].name:"All devices",REPORT_ITEM,report_device,false);
    }
    if (report_kind==CONSUMPTION) {
        struct trend t={0};
        aggregate(&t,report_device);
        metric(232,213,300,t.gaps ? "PARTIAL ENERGY":"ENERGY",t.points || t.integral ?
               fixed3(buf,t.integral/3600000," kWh"):"No readings",HIGHLIGHT);
        metric(550,213,300,"SAMPLED PEAK",t.points ? fixed3(buf,t.peak," kW"):"No readings",TEXT);
        metric(868,213,367,"INCOMPLETE INTERVALS",number(buf,"",t.gaps),t.gaps ? WARN:TEXT);
        panel((box){232,313,1003,342},PANEL,EDGE);
        label(255,329,"Stored demand   /   UTC",BODY,TEXT);
        chart(&t,330,404,853,170);
        button(1024,325,180,bars ? "Bar chart":"Line chart",STYLE,false,false);
        label(255,617,"Only retained intervals contribute. Gaps have no estimated load.",SMALL,MUTED);
        return;
    }
    unsigned count=0,row[ACTIVITY_LIMIT],v[4]={0};
    const char *labels[4]={"New incidents","Commands","Confirmed","Failed"};
    if (retail && snapshot) {
        labels[0]="Available"; labels[1]="Low"; labels[2]="Empty"; labels[3]="Units";
        for (unsigned i=0;i<mall.products;i++) {
            struct product *p=mall.items+i;
            if (p->status==RETIRED || (report_kind==SHORTAGES && p->status==AVAILABLE)) continue;
            row[count++]=i;
            ++v[p->status];
            v[3]+=p->stock;
        }
    } else if (retail) {
        labels[0]="Opening"; labels[1]="Added"; labels[2]="Removed"; labels[3]="Movements";
        for (unsigned i=0;i<mall.movements;i++) {
            const struct movement *m=mall.moves+i;
            if (!in_window(m->time)) continue;
            row[count++]=i;
            ++v[m->action==PRODUCT_ADD ? 0:m->action==STOCK_ADDED ? 1:2];
            ++v[3];
        }
    } else if (snapshot) {
        labels[0]="Unknown"; labels[1]="Online"; labels[2]="Stale"; labels[3]="Offline";
        for (unsigned i=1;i<=place_count;i++) {
            if (!report_anchor(i) || (report_device && i!=report_device)) continue;
            row[count++]=i;
            ++v[mall.devices[i].health];
        }
    } else {
        if (report_kind==STATION_LOG) {
            labels[0]="Connections"; labels[1]="Disconnects"; labels[2]="Stations online"; labels[3]="Changes";
        }
        if (report_kind==CASE_LOG) {
            labels[0]="Opened"; labels[1]="Acknowledged"; labels[2]="Resolved"; labels[3]="Critical";
            button(1023,200,212,severity==1 ? "Warning":severity==2 ? "Critical":"All severities",SEVERITY,false,false);
        }
        for (unsigned i=0;i<mall.activities;i++) {
            const struct activity *a=mall.activity+i;
            if (!activity_match(a)) continue;
            row[count++]=i;
            if (report_kind==STATION_LOG) {
                ++v[a->action==ONLINE_EVENT ? 0:1];
                ++v[3];
            } else if (report_kind==CASE_LOG) {
                ++v[a->action-INCIDENT_OPEN];
                v[3]+=!!(a->cause&(FORCED_OPEN|SIGNAL_LOSS|EXCESS_LOAD|BAD_READING));
            } else {
                v[0]+=a->action==INCIDENT_OPEN;
                v[1]+=a->action==OUTCOME || a->action==TIMER_MISSED;
                v[2]+=a->action==OUTCOME && a->outcome==CONFIRMED;
                v[3]+=(a->action==OUTCOME && a->outcome!=CONFIRMED) || a->action==TIMER_MISSED;
            }
        }
        if (report_kind==STATION_LOG) v[2]=mall.presence;
    }
    if (offset>=count) offset=0;
    label(232,211,number(buf,"Rows   ",count),BODY,TEXT);
    label(418,211,snapshot ? "Live snapshot":retail ? "Recent movements":
        mall.loading_activity ? "Refreshing...":mall.activity_full ? "Recent history only":"Recorded events",BODY,MUTED);
    stamp(767,212,mall.server_time);
    panel((box){232,250,673,420},PANEL,EDGE);
    panel((box){920,250,315,420},PANEL,EDGE);
    label(249,266,snapshot ? retail ? "SKU":"DEVICE":"TIME",SMALL,MUTED);
    label(390,266,retail ? "PRODUCT":snapshot ? "FLOOR":"SUBJECT",SMALL,MUTED);
    label(586,266,retail ? "QUANTITY":snapshot ? "LINK":"ACTIVITY",SMALL,MUTED);
    label(782,266,retail ? "STATE":snapshot ? "STATUS":"DETAIL",SMALL,MUTED);
    label(939,270,"SUMMARY",BODY,HIGHLIGHT);
    for (unsigned i=0;i<4;i++) {
        unsigned scale=count;
        if ((retail && snapshot && i==3) || (report_kind==STATION_LOG && i==2)) scale=v[i];
        report_bar(330+74*i,labels[i],v[i],scale,i==3 ? WARN:ACCENT);
    }
    if (!count) label(249,337,"No data for this selection",BODY,MUTED);
    for (unsigned i=offset;i<count && i<offset+ROWS;i++) {
        int y=309+(i-offset)*42;
        unsigned j=row[i];
        line(246,y-9,888,y-9,EDGE);
        if (retail) {
            const struct movement *m=snapshot ? NULL:mall.moves+j;
            unsigned index=m ? m->id-(client.shop-1)*PRODUCT_LIMIT-1:j;
            if (index>=mall.products) continue;
            const struct product *p=mall.items+index;
            if (m) stamp(249,y,m->time);
            else limited_label(249,y,130,p->sku,HIGHLIGHT);
            limited_label(390,y,185,p->name,TEXT);
            if (m) {
                char *end=decimal(buf,m->before);
                memcpy(end," > ",3);
                decimal(end+3,m->after);
            } else number(buf,"",p->stock);
            label(586,y,buf,SMALL,TEXT);
            unsigned st=m ? m->status:p->status;
            label(782,y,stock_labels[st],SMALL,stock_color(st));
        } else if (snapshot) {
            const struct state *s=mall.devices+j;
            label(249,y,places[j].name,SMALL,TEXT);
            label(390,y,places[places[j].floor].name,SMALL,MUTED);
            label(586,y,health[s->health],SMALL,tone(s));
            label(782,y,s->active ? "Fault":s->suspended ? "Paused":s->health==FRESH ? "OK":"--",SMALL,tone(s));
        } else {
            const struct activity *a=mall.activity+j;
            stamp(249,y,a->time);
            label(390,y,a->device ? places[a->device].name:number(buf,"WS-",a->node),SMALL,TEXT);
            status(586,y,summary_action(a,other),a->active ? WARN:HIGHLIGHT);
            const char *extra=a->incident ? number(buf,"#",a->incident):"";
            if (a->action==REQUESTED || a->action==OUTCOME)
                extra=places[a->device].kind==DOOR ? (a->command ? "Lock":"Unlock"):
                    number(buf,places[a->device].kind==SPEAKER ? "Msg ":"% ",a->command);
            label(782,y,extra,SMALL,MUTED);
        }
    }
    button(598,613,124,"Previous",PREV,false,!offset);
    button(736,613,146,"Next",NEXT,false,offset+ROWS>=count);
    label(249,622,"Select report title to cycle",SMALL,MUTED);
}
