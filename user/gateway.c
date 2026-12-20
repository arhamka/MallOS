#include "gateway.h"
#include "permissions.h"
#include <string.h>

// One authenticated multiplexed simulator stream. Every report and
// command has a per-anchor MAC tied to this connection's random nonce.
struct packet {
    unsigned version, id, serial, bits, request, result, length, direction;
    uint8_t pixels[FRAME_BYTES], tag[32];
};
_Static_assert(sizeof(struct packet)==256,"Field v1");
static struct packet input;
static struct channel {
    long tick, deadline;
    unsigned serial;
    uint8_t pixels[FRAME_BYTES];
} channels[MAX_PLACES+1];
static uint8_t key[32], nonce[32];
static long listener, stream, last, started;
static unsigned have;
struct state devices[MAX_PLACES+1], archive[ARCHIVE];
unsigned archived, reports, rejected, frames, completed, failed_commands;
bool gateway_fault;

static bool camera(unsigned bits) { return bits<=1; }
static bool door(unsigned bits) {
    return bits<16 && (!(bits&(HELD|FORCED)) || (bits&OPENED));
}
static const struct adapter {
    unsigned kind;
    bool (*valid)(unsigned);
} adapters[]={{0,NULL},{CAMERA,camera},{DOOR,door}};

static bool registered(unsigned id) {
    if (!id || id>place_count || !sealed)
        return false;
    unsigned a=places[id].adapter;
    return a && a<sizeof(adapters)/sizeof(*adapters) && adapters[a].kind==places[id].kind;
}
static unsigned fault(unsigned id,unsigned bits,unsigned health) {
    if (health==DISCONNECTED)
        return UNREACHABLE;
    if (places[id].kind==CAMERA)
        return bits ? SIGNAL_LOSS:0;
    return (bits&FORCED ? FORCED_OPEN:0) | (bits&HELD ? HELD_OPEN:0);
}
bool state_valid(const struct record *r) {
    unsigned id=r->target;
    if (!registered(id))
        return false;
    if (r->action==VIEWED)
        return places[id].kind==CAMERA && r->actor && r->station;
    const struct state *s=&r->data.state;
    if (s->device!=id || s->suspended>1 || s->version!=r->seq || s->health>DISCONNECTED ||
        !adapters[places[id].adapter].valid(s->bits) || s->outcome>UNCERTAIN ||
        s->stage>RESOLVED || s->incident>s->version || s->request>s->version ||
        s->operator_id>=USERS || s->closer>=USERS || s->requester>=USERS ||
        s->station>STATIONS || s->command>1 ||
        (s->request && (places[id].kind!=DOOR || places[id].flags!=OPERABLE)) ||
        s->active!=fault(id,s->bits,s->health) || (s->active && (!s->stage || s->stage==RESOLVED)))
        return false;
    const struct state *old=devices+id;
    switch (r->action) {
    case DEVICE_POLICY:
        return r->actor && users[r->actor].role==ADMIN && s->suspended!=old->suspended &&
               s->health==UNKNOWN_LINK && !s->active && old->outcome!=PENDING;
    case INCIDENT_OPEN: return s->incident==r->seq && s->active && s->stage==RAISED;
    case INCIDENT_ACK: return old->stage==RAISED && s->stage==ASSIGNED && s->operator_id==r->actor;
    case INCIDENT_CLOSE: return old->stage==ASSIGNED && s->stage==RESOLVED && s->closer==r->actor;
    case REQUESTED: return s->request==r->seq && s->outcome==PENDING && r->actor==s->requester;
    case OUTCOME: return old->outcome==PENDING && old->request==s->request && s->outcome>PENDING;
    default: return r->action==STATE_CHANGE;
    }
}
void state_apply(const struct record *r) {
    if (r->action==VIEWED)
        return;
    struct state s=r->data.state;
    devices[r->target]=s;
    if (r->action==INCIDENT_CLOSE)
        archive[archived++%ARCHIVE]=s;
    if (r->action==OUTCOME) {
        completed+=s.outcome==CONFIRMED;
        failed_commands+=s.outcome!=CONFIRMED;
    }
}
static bool persist(struct state *s,unsigned action,unsigned actor,unsigned station,unsigned op) {
    s->version=sequence+1;
    if (!commit(&(struct record){.action=action,.actor=actor,.station=station,.target=s->device,
                .operation=op,.result=action==OUTCOME && s->outcome!=CONFIRMED ? UNAVAILABLE:SUCCESS,
                .data.state=*s})) {
        gateway_fault=true;
        PRINT("Gateway storage failure");
        return false;
    }
    print("Gateway device=%u event=%u health=%u bits=%u incident=%u stage=%u outcome=%u seq=%u",
          s->device,action,s->health,s->bits,s->incident,s->stage,s->outcome,s->version);
    return true;
}
static bool transition(unsigned id,unsigned health,unsigned bits) {
    struct state s=devices[id];
    unsigned utc=call(WALL_TIME,0,0);
    if (health==FRESH)
        s.reported=utc;
    if (s.health==health && s.bits==bits) {
        devices[id].reported=s.reported;
        return true;
    }
    s.device=id;
    s.health=health;
    s.bits=bits;
    s.active=fault(id,bits,health);
    unsigned action=STATE_CHANGE;
    if (s.active && (!s.stage || s.stage==RESOLVED)) {
        action=INCIDENT_OPEN;
        s.stage=RAISED;
        s.incident=sequence+1;
        s.created=utc;
        s.operator_id=s.closer=s.cause=0;
    }
    if (s.stage==RAISED || s.stage==ASSIGNED) {
        s.cause|=s.active;
        s.updated=utc;
    }
    return persist(&s,action,0,0,s.active);
}
static void finish(unsigned id,unsigned outcome) {
    struct state s=devices[id];
    s.outcome=outcome;
    persist(&s,OUTCOME,s.requester,s.station,s.request);
}
bool fresh(unsigned id) {
    return registered(id) && !gateway_fault && devices[id].health==FRESH &&
           channels[id].tick && now()-channels[id].tick<1000;
}
const uint8_t *frame_bytes(unsigned id) {
    return fresh(id) && places[id].kind==CAMERA && !devices[id].bits ? channels[id].pixels:NULL;
}

static void tag(const struct packet *p,uint8_t out[32]) {
    br_hmac_key_context k;
    br_hmac_context h;
    uint8_t derived[32];
    br_hmac_key_init(&k,&br_sha256_vtable,key,32);
    br_hmac_init(&h,&k,32);
    br_hmac_update(&h,&p->id,4);
    br_hmac_out(&h,derived);
    br_hmac_key_init(&k,&br_sha256_vtable,derived,32);
    br_hmac_init(&h,&k,32);
    br_hmac_update(&h,nonce,32);
    br_hmac_update(&h,p,offsetof(struct packet,tag));
    br_hmac_out(&h,out);
    crypto_wipe(derived,sizeof(derived));
    crypto_wipe(&k,sizeof(k));
    crypto_wipe(&h,sizeof(h));
}
static bool ingest(const struct packet *p) {
    unsigned id=p->id;
    if (!registered(id) || devices[id].suspended || p->version!=1 || p->direction || !p->serial ||
        p->serial<=channels[id].serial || !adapters[places[id].adapter].valid(p->bits))
        return false;
    bool cam=places[id].kind==CAMERA;
    if (p->length!=(cam && !p->bits ? FRAME_BYTES:0) || p->result>2 ||
        (!p->length && memcmp(p->pixels,(uint8_t[FRAME_BYTES]){0},FRAME_BYTES)))
        return false;
    uint8_t expected[32];
    tag(p,expected);
    if (crypto_verify32(expected,p->tag))
        return false;
    struct state *s=devices+id;
    if (p->request || p->result) {
        if (cam || !p->result || s->outcome!=PENDING || s->request!=p->request ||
            now()>=channels[id].deadline ||
            (p->result==1 && !!(p->bits&LOCKED_BIT)!=s->command))
            return false;
    }
    if (!transition(id,FRESH,p->bits))
        return false;
    channels[id].serial=p->serial;
    channels[id].tick=now();
    if (p->length) {
        frames++;
        memcpy(channels[id].pixels,p->pixels,FRAME_BYTES);
    }
    if (p->request)
        finish(id,p->result==1 ? CONFIRMED:REJECTED);
    reports++;
    return true;
}
static void disconnect_field(void) {
    if (stream)
        call(SOCK_CLOSE,stream,0);
    stream=have=0;
}
unsigned operate_device(unsigned id,unsigned op,unsigned value,uint64_t version,
                        unsigned user,unsigned station) {
    if (op==SET_DEVICE) {
        if (users[user].role!=ADMIN)
            return FORBIDDEN;
        if (!registered(id) || value>1)
            return BAD_FRAME;
        struct state next=devices[id];
        if (next.version!=version || next.suspended==value || next.active ||
            next.outcome==PENDING || next.stage==RAISED || next.stage==ASSIGNED)
            return CONFLICT;
        next.suspended=value;
        next.health=UNKNOWN_LINK;
        if (!persist(&next,DEVICE_POLICY,user,station,op))
            return UNAVAILABLE;
        channels[id].tick=now();
        return SUCCESS;
    }
    if (!(rights(users[user].role,op==SET_LOCK ? DOORS:INCIDENTS)&CHANGE))
        return FORBIDDEN;
    if (!registered(id) || value>1)
        return BAD_FRAME;
    struct state s=devices[id];
    unsigned role=users[user].role;
    if (op==SET_LOCK) {
        if (!(rights(role,DOORS)&CHANGE) || places[id].kind!=DOOR || places[id].flags!=OPERABLE)
            return FORBIDDEN;
        if (!stream || !channels[id].serial || !fresh(id))
            return UNAVAILABLE;
        if (s.version!=version || s.outcome==PENDING)
            return REPEATED;
        if (s.bits&OPENED)
            return CONFLICT;
        s.command=value;
        s.request=sequence+1;
        s.requester=user;
        s.station=station;
        s.outcome=PENDING;
        if (!persist(&s,REQUESTED,user,station,op))
            return UNAVAILABLE;
        struct packet p={.version=1,.id=id,.serial=channels[id].serial,.bits=value,
                         .request=s.request,.direction=1};
        tag(&p,p.tag);
        channels[id].deadline=now()+1500;
        if (call3(SOCK_SEND,stream,(long)&p,sizeof(p))!=sizeof(p)) {
            disconnect_field();
            finish(id,UNCERTAIN);
            return UNAVAILABLE;
        }
        return SUCCESS;
    }
    if (!(rights(role,INCIDENTS)&CHANGE))
        return FORBIDDEN;
    if (s.version!=version || value)
        return CONFLICT;
    if (op==ACK_FAULT && s.stage==RAISED) {
        s.stage=ASSIGNED;
        s.operator_id=user;
    } else if (op==CLOSE_FAULT && s.stage==ASSIGNED && !s.active && fresh(id)) {
        s.stage=RESOLVED;
        s.closer=user;
    } else
        return BAD_STATE;
    s.updated=call(WALL_TIME,0,0);
    return persist(&s,op==ACK_FAULT ? INCIDENT_ACK:INCIDENT_CLOSE,user,station,op) ? SUCCESS:UNAVAILABLE;
}
bool field_listener_enabled(void) { return listener>0; }
void field_start(void) {
    if (!sealed)
        return;
    started=now();
    for (unsigned i=1;i<=place_count;i++) {
        if (!registered(i) || devices[i].suspended)
            continue;
        devices[i].device=i;
        if (devices[i].outcome==PENDING)
            finish(i,UNCERTAIN);
        if (devices[i].health==FRESH)
            transition(i,LATE,devices[i].bits);
    }
    long n=call(DEVICE_KEY,(long)key,sizeof(key));
    if (n==MISSING)
        return;
    CHECK(n==32);
    listener=call(SOCK_OPEN,0,0);
    CHECK(listener>0 && !call(SOCK_BIND,listener,9000) && !call(SOCK_LISTEN,listener,2));
}
void field_poll(void) {
    if (!listener || gateway_fault)
        return;
    if (stream && now()-last>2000)
        disconnect_field();
    if (!stream) {
        long fd=call(SOCK_ACCEPT,listener,0);
        if (fd>0) {
            random_bytes(nonce,sizeof(nonce));
            stream=fd;
            if (call3(SOCK_SEND,fd,(long)nonce,sizeof(nonce))!=sizeof(nonce))
                disconnect_field();
            else {
                last=now();
                for (unsigned i=1;i<=place_count;i++)
                    channels[i].serial=0;
                PRINT("Gateway challenge sent");
            }
        }
    }
    for (unsigned i=0;stream && i<4;i++) {
        long n=call3(SOCK_RECV,stream,(long)&input+have,sizeof(input)-have);
        if (n==AGAIN)
            break;
        if (n<=0) {
            disconnect_field();
            break;
        }
        have+=n;
        if (have==sizeof(input)) {
            have=0;
            if (ingest(&input))
                last=now();
            else
                rejected++;
        }
    }
    for (unsigned i=1;i<=place_count && !gateway_fault;i++) {
        if (!registered(i) || devices[i].suspended)
            continue;
        struct state *s=devices+i;
        long age=now()-(channels[i].tick ? channels[i].tick:started);
        if (s->outcome==PENDING && now()>=channels[i].deadline)
            finish(i,UNCERTAIN);
        if (age>=3000 && s->health!=DISCONNECTED)
            transition(i,DISCONNECTED,s->bits);
        else if (age>=1000 && s->health==FRESH)
            transition(i,LATE,s->bits);
    }
}
