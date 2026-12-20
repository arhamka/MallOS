#include "gateway.h"
#include "permissions.h"
#include <string.h>

struct schedule timers[MAX_PLACES+1];
unsigned running_timers, timer_runs, timer_errors;

// A UTC day mask starts on Sunday. Each edge belongs to its own day.
static unsigned next_edge(const struct schedule *t,unsigned after) {
    if (!t->enabled) return 0;
    unsigned day=after/86400;
    for (unsigned i=0;i<=7;i++,day++) {
        if (!(t->days & (1u<<((day+4)%7)))) continue;
        unsigned start=day*86400+t->start, end=day*86400+t->end;
        if (start>after && (end<=after || start<end)) return start;
        if (end>after) return end;
    }
    return 0;
}

bool valid_timer(const struct record *r) {
    const struct schedule *t=&r->data.timer;
    if (!extended || !r->target || r->target>place_count ||
        places[r->target].kind!=LIGHT || places[r->target].flags!=OPERABLE ||
        t->device!=r->target || t->version!=r->seq || t->start>=86400 || t->end>=86400 ||
        t->start==t->end || !t->level || t->level>100 || !t->days || t->days>127 ||
        t->enabled>1 || t->manual>1 || !t->actor || t->actor>=USERS ||
        t->result>UNCERTAIN || t->next)
        return false;
    return r->action==TIMER_MISSED ? t->last>timers[t->device].last :
           r->actor && users[r->actor].enabled && (rights(users[r->actor].role,LIGHTING)&CHANGE);
}
void timer_apply(const struct record *r) {
    struct schedule *t=timers+r->target;
    if (r->action==TIMER_EDIT || r->action==TIMER_MISSED) {
        running_timers-=t->enabled;
        *t=r->data.timer;
        running_timers+=t->enabled;
        timer_errors+=r->action==TIMER_MISSED;
    } else if (r->action==REQUESTED && r->data.state.automatic) {
        t->last=r->data.control.edge;
        t->result=PENDING;
        t->version=r->seq;
        ++timer_runs;
    } else if (r->action==OUTCOME) {
        if (r->data.state.automatic) {
            t->result=r->data.state.outcome;
            timer_errors+=t->result!=CONFIRMED;
        } else if (r->data.state.outcome==CONFIRMED)
            t->manual=1;
        t->version=r->seq;
    }
    t->device=r->target;
}
unsigned edit_timer(const struct body *q,unsigned user,unsigned node) {
    unsigned id=q->target;
    if (!(rights(users[user].role,LIGHTING)&CHANGE) || !extended ||
        !id || id>place_count || places[id].kind!=LIGHT || places[id].flags!=OPERABLE)
        return FORBIDDEN;
    struct schedule t=timers[id];
    if (q->after!=t.version || devices[id].outcome==PENDING)
        return CONFLICT;
    if (q->op==RESUME_TIMER) {
        if (q->status || q->value || q->timestamp || !t.manual || !t.actor) return BAD_STATE;
    } else {
        if (q->timestamp>=86400 || q->status>=86400 || q->timestamp==q->status ||
            q->value>65535 || !(q->value&255) || (q->value&255)>100 || !(q->value&32512))
            return BAD_FRAME;
        t.start=q->status;
        t.end=q->timestamp;
        t.level=q->value&255;
        t.days=(q->value>>8)&127;
        t.enabled=q->value>>15;
        t.actor=user;
    }
    t.device=id;
    t.manual=0;
    t.version=sequence+1;
    return commit(&(struct record){.action=TIMER_EDIT,.actor=user,.station=node,
            .target=id,.operation=q->op,.data.timer=t}) ? SUCCESS:UNAVAILABLE;
}
unsigned timer_page(const struct body *q,struct body *b) {
    if (q->target>=AREAS || q->value || q->status || q->timestamp || q->after)
        return BAD_FRAME;
    unsigned i=q->target;
    while (i<AREAS && b->value<4) {
        unsigned id=BASE_PLACES+2+3*i++;
        struct schedule t=timers[id];
        t.device=id;
        t.next=next_edge(&t,b->timestamp);
        memcpy(b->data+sizeof(t)*b->value++,&t,sizeof(t));
    }
    b->target=i<AREAS ? i:0;
    return SUCCESS;
}
void poll_timers(void) {
    static long previous;
    if (!extended || !running_timers || gateway_fault)
        return;
    long utc=call(WALL_TIME,0,0);
    if (utc<1704067200 || utc>=4102444800L || utc<=previous) return;
    previous=utc;
    for (unsigned i=0;i<AREAS && !gateway_fault;i++) {
        unsigned id=BASE_PLACES+2+3*i;
        struct schedule t=timers[id];
        if (!t.enabled || t.manual || t.last>=utc || next_edge(&t,utc-1)!=utc)
            continue;
        unsigned level=utc%86400==t.start ? t.level:0;
        unsigned error=users[t.actor].enabled ?
            dispatch_device(id,RUN_TIMER,level,devices[id].version,t.actor,0,utc):FORBIDDEN;
        if (error && timers[id].last!=utc && !gateway_fault) {
            t.last=utc;
            t.version=sequence+1;
            t.result=REJECTED;
            if (!commit(&(struct record){.action=TIMER_MISSED,.target=id,.actor=t.actor,
                        .result=error,.operation=RUN_TIMER,.data.timer=t}))
                gateway_fault=true;
            else
                controller_failure(id);
        }
        print("Timer zone=%u edge=%u level=%u error=%u",id,(unsigned)utc,level,error);
    }
}
