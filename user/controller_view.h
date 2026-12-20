// Shared native forms. The proposal retains the version seen when the
// editor opened, even if a later refresh replaces the underlying row.
static struct control fields[6];
static struct body proposal;
static unsigned editing,level_draft,light_focus,template_id=1,days;
static bool timer_on;
static char review[64];

static void reset_form(void) {
    for (int i=0;i<view.count;i++)
        if (controls[i].kind==SECRET) clear(controls+i);
    crypto_wipe(fields,sizeof(fields));
    crypto_wipe(&proposal,sizeof(proposal));
    memset(review,0,sizeof(review));
    editing=light_focus=0;
    template_id=1;
}
static void set_text(unsigned j,const char *s) {
    struct control *c=fields+j;
    clear(c);
    c->length=c->caret=strlen(s);
    memcpy(c->text,s,c->length+1);
    c->anchor=0;
}
static void set_value(unsigned j,unsigned value) {
    char buf[16];
    decimal(buf,value);
    set_text(j,buf);
}
static void input_field(unsigned j,int x,int y,int w,const char *title) {
    label(x,y,title,SMALL,MUTED);
    if (confirm_op || view.count>=128) return;
    struct control *c=fields+j;
    c->kind=j==5 ? SECRET:FIELD;
    c->caption="";
    c->bounds=(box){x,y+24,w,42};
    int i=view.count;
    clickable(c->bounds,INPUT_ID+j,false);
    controls[i]=*c;
    struct view single={c,1,view.focus==i ? 0:-1,view.hover==i ? 0:-1,-1,0};
    draw_controls(&single);
}
static unsigned numeric(unsigned j) {
    unsigned value=0;
    if (!fields[j].length) return UINT32_MAX;
    for (const char *p=fields[j].text;*p;p++) {
        if (*p<'0' || *p>'9' || value>99999999) return UINT32_MAX;
        value=value*10+*p-'0';
    }
    return value;
}
static void format_time(char *out,unsigned sec) {
    for (int j=4;j>=0;j-=2) {
        out[j]='0'+sec%60/10;
        out[j+1]='0'+sec%10;
        sec/=60;
    }
    out[6]=0;
}
static unsigned read_time(unsigned j) {
    unsigned n=numeric(j);
    if (fields[j].length!=6 || n>=240000 || n%100>=60 || n/100%100>=60) return 86400;
    return n/10000*3600+n/100%100*60+n%100;
}
static void review_form(const char *summary) {
    memcpy(review,summary,strlen(summary)+1);
    confirm_op=proposal.op;
    confirm_id=proposal.target;
    view.focus=view.hover=-1;
    mall.notice=NULL;
    print("Center confirmation device=%u op=%u",confirm_id,confirm_op);
}
static void schedule_form(void) {
    panel((box){232,156,1004,513},PANEL,EDGE);
    label(264,182,places[selected].name,BOLD,CYAN);
    label(466,182,"Weekly schedule   /   UTC",BOLD,TEXT);
    input_field(0,264,244,262,"Start   HHMMSS");
    input_field(1,546,244,262,"End   HHMMSS");
    input_field(2,828,244,262,"Brightness   1 to 100 %");
    const char *const names[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    for (unsigned i=0;i<7;i++)
        button(264+119*i,344,110,names[i],DAY_ID+i,days&(1u<<i),false);
    button(264,404,215,timer_on ? "Enabled":"Disabled",ENABLE,timer_on,false);
    button(493,404,228,"All days",DAILY,false,false);
    button(735,404,355,"Demo window   /   starts in 20 s",QUICK,false,false);
    label(264,475,"Each selected day has two UTC events. The end event turns lights off.",BODY,TEXT);
    label(264,510,"Saving releases manual override. Missed events are skipped.",BODY,MUTED);
    button(264,585,180,"Cancel",DISMISS,false,false);
    button(884,585,206,"Review schedule",REVIEW,true,client.stale || mall.pending);
}
static void controller_view(void) {
    if (editing==SET_TIMER) {
        schedule_form();
        return;
    }
    bool light=screen==LIGHTS;
    unsigned kind=light ? LIGHT:SPEAKER,active=0,total=0,offline=0;
    char buf[64];
    area_picker();
    for (unsigned i=1;i<=place_count;i++) {
        if (places[i].kind!=kind || !in_area(i)) continue;
        if (!selected) selected=i;
        total++;
        active+=mall.devices[i].health==FRESH && !!mall.devices[i].bits;
        offline+=mall.devices[i].health!=FRESH;
    }
    label(652,155,number(buf,"Zones   ",total),BODY,TEXT);
    label(800,155,number(buf,light ? "On   ":"Playing   ",active),BODY,CYAN);
    label(984,155,number(buf,"Unavailable   ",offline),BODY,offline ? WARN:MUTED);
    panel((box){232,204,421,470},PANEL,EDGE);
    label(248,222,"ZONE",SMALL,MUTED);
    label(415,222,"LEVEL / STATE",SMALL,MUTED);
    label(556,222,"LINK",SMALL,MUTED);
    unsigned n=0;
    for (unsigned i=1;i<=place_count;i++) {
        if (places[i].kind!=kind || !in_area(i)) continue;
        struct state *s=mall.devices+i;
        int y=254+51*n++;
        box b={240,y,405,47};
        bool hot=clickable(b,SELECT_ID+i,false);
        panel(b,i==selected ? ACTIVE:PANEL,hot ? TEXT:i==selected ? TEAL:PANEL);
        label(249,y+4,places[i].name,SMALL,TEXT);
        label(249,y+24,places[places[i].floor].name,SMALL,MUTED);
        char *end=decimal(buf,s->bits);
        memcpy(end," %",3);
        label(415,y+12,s->outcome==PENDING ? "Pending":s->health!=FRESH ? "--":
              light && s->bits ? buf:condition(s),SMALL,s->active ? RED:CYAN);
        label(556,y+12,health[s->health],SMALL,tone(s));
    }
    if (!selected) {
        label(248,265,"No endpoints in this zone",BODY,MUTED);
        return;
    }
    const struct place *p=places+selected;
    const struct state *s=mall.devices+selected;
    const struct schedule *t=mall.timers+selected;
    bool edit=(rights(client.role,light ? LIGHTING:PA)&CHANGE) && p->flags==OPERABLE;
    bool blocked=!edit || mall.pending || client.stale || s->outcome==PENDING;
    // OUTCOME also versions the rule. Until the corresponding page is
    // synchronized, a visible device ACK alone cannot authorize an edit.
    bool syncing=light && t->version<s->request;
    bool disabled=blocked || s->health!=FRESH || s->suspended;
    panel((box){668,204,568,470},PANEL,EDGE);
    label(688,219,p->name,BOLD,TEXT);
    label(853,222,places[p->zone].name,SMALL,CYAN);
    stamp(1070,222,s->reported);
    label(688,260,results[s->outcome],BODY,s->outcome>=REJECTED ? RED:CYAN);
    label(865,261,!edit ? "View only":s->suspended ? "Suspended":health[s->health],SMALL,MUTED);
    button(1020,250,194,"Show on map",LOCATE,false,false);
    line(689,301,1214,301,EDGE);
    if (light) {
        if (light_focus!=selected) {
            light_focus=selected;
            level_draft=s->bits;
        }
        char *end=decimal(buf,level_draft);
        memcpy(end," %",3);
        label(688,315,"Brightness",BODY,TEXT);
        label(845,315,buf,BODY,CYAN);
        button(1020,310,194,"Apply level",SUBMIT,true,disabled);
        bool hot=clickable((box){692,352,520,30},SLIDER,disabled);
        int x=702+level_draft*5;
        fill((box){702,365,500,5},EDGE);
        if (x>702) fill((box){702,365,x-702,5},TEAL);
        panel((box){x-6,356,13,22},disabled ? OFF:CYAN,hot ? TEXT:TEAL);
        const char *const presets[]={"Off","25 %","50 %","75 %","On"};
        for (unsigned i=0;i<5;i++)
            button(688+i*107,391,98,presets[i],PRESET_ID+i,level_draft==i*25,disabled);
        label(688,450,t->manual ? "Manual override":t->enabled ? "Weekly schedule":"Rule disabled",BODY,CYAN);
        label(920,451,t->actor ? results[t->result]:"No schedule",SMALL,MUTED);
        label(688,487,"Next UTC event",SMALL,MUTED);
        if (t->next && !t->manual) stamp(842,487,t->next);
        else label(842,487,"Paused",SMALL,MUTED);
        button(1020,443,194,syncing ? "Updating...":"Schedule",EDIT_RULE,false,blocked || syncing);
        button(1020,489,194,"Resume",RESUME,false,blocked || syncing || !t->manual || !t->actor);
    } else {
        label(688,318,"Simulated announcement   /   no audio",BODY,TEXT);
        button(688,356,82,"Prev",TEMPLATE_PREV,false,false);
        label(791,365,announcement(template_id),SMALL,CYAN);
        button(1132,356,82,"Next",TEMPLATE_NEXT,false,false);
        button(688,408,260,"Review announcement",SUBMIT,true,disabled || s->bits);
        label(968,418,s->health!=FRESH ? "Unavailable":s->bits>=8 ? "Playing":
            s->bits ? "Starting":s->outcome==CONFIRMED ? "Completed":"Idle",BODY,CYAN);
        label(688,470,"Last request",SMALL,MUTED);
        label(830,470,s->request ? announcement(s->command):"None",SMALL,TEXT);
    }
    line(688,530,1214,530,EDGE);
    label(688,544,"RECENT COMMANDS   /   UTC",SMALL,MUTED);
    unsigned count=0;
    for (unsigned i=0;i<mall.activities && count<2;i++) {
        const struct activity *a=mall.activity+i;
        if (a->device!=selected || a->action!=OUTCOME) continue;
        int y=572+count++*28;
        stamp(688,y,a->time);
        label(833,y,number(buf,a->automatic ? "Auto #":"User #",a->actor),SMALL,TEXT);
        label(947,y,number(buf,light ? "Level ":"Msg ",a->command),SMALL,CYAN);
        label(1055,y,results[a->outcome],SMALL,a->outcome==CONFIRMED ? OK:WARN);
    }
    if (!count) label(688,578,mall.loading_activity ? "Loading history":"No recent commands",SMALL,MUTED);
    if (s->incident) button(688,625,270,number(buf,"Open case  #",s->incident),RELATED,false,false);
}
static void timer_inputs(unsigned start,unsigned end) {
    char time[8];
    format_time(time,start);
    set_text(0,time);
    format_time(time,end);
    set_text(1,time);
}
static void controller_action(unsigned action) {
    if (action>=DAY_ID && action<DAY_ID+7) {
        days^=1u<<(action-DAY_ID);
        return;
    }
    if (action>=PRESET_ID && action<PRESET_ID+5) {
        level_draft=25*(action-PRESET_ID);
        return;
    }
    const struct schedule *t=mall.timers+selected;
    switch (action) {
    case EDIT_RULE:
        mall.notice=NULL;
        editing=SET_TIMER;
        proposal=(struct body){.op=editing,.target=selected,.after=t->version,.name="confirm"};
        timer_inputs(t->actor ? t->start:28800,t->actor ? t->end:75600);
        set_value(2,t->actor ? t->level:level_draft ? level_draft:75);
        days=t->actor ? t->days:127;
        timer_on=!t->actor || t->enabled;
        view.focus=view.hover=-1;
        break;
    case ENABLE: timer_on=!timer_on; break;
    case DAILY: days=127; break;
    case QUICK:
        timer_inputs((mall.power.time+20)%86400,(mall.power.time+35)%86400);
        days=127;
        timer_on=true;
        break;
    case RESUME:
        proposal=(struct body){.op=RESUME_TIMER,.target=selected,.after=t->version,.name="confirm"};
        review_form("Release manual hold and resume the rule?");
        break;
    case REVIEW: {
        unsigned start=read_time(0),end=read_time(1),v=numeric(2);
        if (start>=86400 || end>=86400 || start==end || !days || !v || v>100) {
            mall.notice="Check times, days and brightness.";
            return;
        }
        proposal.status=start;
        proposal.timestamp=end;
        proposal.value=v|(days<<8)|(timer_on<<15);
        review_form(timer_on ? "Enable these weekly UTC events?":"Disable the weekly rule?");
        break;
    }
    case TEMPLATE_PREV: template_id=template_id==1 ? 5:template_id-1; break;
    case TEMPLATE_NEXT: template_id=template_id%5+1; break;
    case SUBMIT:
        proposal=(struct body){.op=screen==LIGHTS ? SET_LIGHT:ANNOUNCE,.target=selected,
            .after=mall.devices[selected].version,.value=screen==LIGHTS ? level_draft:template_id,.name="confirm"};
        if (screen==LIGHTS) {
            char summary[64]="Set brightness to ";
            char *end=decimal(summary+strlen(summary),level_draft);
            memcpy(end," %?",4);
            review_form(summary);
        } else review_form(announcement(template_id));
        break;
    }
}
