#include "db.h"
#include <string.h>

// Bounded index of committed operational transitions. Excludes all
// credentials, directory, stock and account events by construction.
static struct activity recent[ACTIVITY_LIMIT];
static unsigned used;
void activity_apply(const struct record *r) {
    struct activity a={.seq=r->seq,.time=r->time,.actor=r->actor,.node=r->station,.action=r->action};
    if (r->action==TIMER_EDIT || r->action==TIMER_MISSED) {
        const struct schedule *t=&r->data.timer;
        a.device=t->device;
        a.command=t->level;
        a.automatic=1;
        a.bits=t->enabled;
        a.outcome=t->result;
    } else if (r->action>=STATE_CHANGE && r->action<=DEVICE_POLICY && r->action!=VIEWED) {
        const struct state *s=&r->data.state;
        a.device=s->device;
        a.health=s->health;
        a.bits=s->bits;
        a.cause=s->cause;
        a.active=s->active;
        a.stage=s->stage;
        a.incident=s->incident;
        a.suspended=s->suspended;
        a.command=s->command;
        a.outcome=s->outcome;
        a.automatic=s->automatic;
        a.request=s->request;
    } else if (r->action!=ONLINE_EVENT && r->action!=OFFLINE_EVENT) return;
    recent[used++%ACTIVITY_LIMIT]=a;
}
static bool can_report(unsigned role,const struct activity *a) {
    if (role==ADMIN || role==MANAGER) return true;
    if (!a->device) return false;
    unsigned kind=places[a->device].kind;
    return kind>=METER ? facility_access(role,kind) : role==SECURITY;
}
unsigned activity_page(const struct body *q,struct body *b,unsigned user) {
    unsigned role=users[user].role;
    if (role==TENANT) return FORBIDDEN;
    if (!extended) return UNAVAILABLE;
    if (q->target>sequence || q->after || q->value || q->status || q->timestamp) return BAD_FRAME;
    unsigned count=used>ACTIVITY_LIMIT ? ACTIVITY_LIMIT:used;
    b->status=used>ACTIVITY_LIMIT;
    unsigned last=0;
    for (unsigned i=0;i<count;i++) {
        const struct activity *a=recent+(used-1-i)%ACTIVITY_LIMIT;
        if ((q->target && a->seq>=q->target) || !can_report(role,a)) continue;
        if (b->value==6) {
            b->target=last;
            break;
        }
        last=a->seq;
        memcpy(b->data+b->value++*sizeof(*a),a,sizeof(*a));
    }
    return SUCCESS;
}
