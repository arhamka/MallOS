#include "energy.h"
#include "permissions.h"
#include <string.h>

// One authenticated multiplexed simulator stream. Every report and
// command has a per-anchor MAC tied to this connection's random nonce.
struct packet {
    unsigned version, id, serial, bits, request, result, length, direction;
    uint8_t pixels[FRAME_BYTES], tag[32];
};
_Static_assert(sizeof(struct packet)==256,"Field v1");
static struct packet input[16];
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
unsigned poll_max;
bool gateway_fault;

static bool camera(unsigned bits) { return bits<=1; }
static bool door(unsigned bits) {
    return bits<16 && (!(bits&(HELD|FORCED)) || (bits&OPENED));
}
static bool meter(unsigned level) { return level<=3; }
static bool light(unsigned value) { return value<=100; }
static bool speaker(unsigned value) { return value<=5 || (value>=9 && value<=13); }
static const struct adapter {
    unsigned kind;
    bool (*valid)(unsigned);
} adapters[]={{0,NULL},{CAMERA,camera},{DOOR,door},{METER,meter},{LIGHT,light},{SPEAKER,speaker}};

static bool registered(unsigned id) {
    if (!id || id>place_count || !sealed)
        return false;
    unsigned a=places[id].adapter;
    return a && a<sizeof(adapters)/sizeof(*adapters) && adapters[a].kind==places[id].kind;
}
static bool valid_command(unsigned id, unsigned command) {
    unsigned kind=places[id].kind;
    return places[id].flags==OPERABLE && ((kind==DOOR && command<=1) ||
           (kind==LIGHT && command<=100) || (kind==SPEAKER && command>=1 && command<=5));
}
static unsigned fault(unsigned id,unsigned bits,unsigned health,bool failure) {
    if (failure) return COMMAND_FAULT;
    if (health==DISCONNECTED)
        return UNREACHABLE;
    if (places[id].kind==CAMERA)
        return bits ? SIGNAL_LOSS:0;
    if (places[id].kind==METER)
        return bits==3 ? BAD_READING : bits==2 ? EXCESS_LOAD : bits==1 ? HIGH_LOAD:0;
    if (places[id].kind> METER) return 0;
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
        s->station>STATIONS || s->automatic>1 || s->failure>1 ||
        (s->automatic && places[id].kind!=LIGHT) || (s->failure && places[id].kind<LIGHT) ||
        (s->request ? !valid_command(id,s->command) : s->command!=0) ||
        s->active!=fault(id,s->bits,s->health,s->failure) || (s->active && (!s->stage || s->stage==RESOLVED)))
        return false;
    const struct state *old=devices+id;
    switch (r->action) {
    case DEVICE_POLICY:
        return r->actor && users[r->actor].role==ADMIN && s->suspended!=old->suspended &&
               s->health==UNKNOWN_LINK && !s->active && old->outcome!=PENDING;
    case INCIDENT_OPEN: return s->incident==r->seq && s->active && s->stage==RAISED;
    case INCIDENT_ACK: return old->stage==RAISED && s->stage==ASSIGNED && s->operator_id==r->actor;
    case INCIDENT_CLOSE: return old->stage==ASSIGNED && s->stage==RESOLVED && s->closer==r->actor;
    case REQUESTED:
        if (s->automatic && (r->operation!=RUN_TIMER || r->data.control.edge<=timers[id].last ||
            r->data.control.edge>r->time || r->actor!=timers[id].actor)) return false;
        return s->request==r->seq && s->outcome==PENDING && r->actor==s->requester;
    case OUTCOME: return old->outcome==PENDING && old->request==s->request && s->outcome>PENDING;
    default: return r->action==STATE_CHANGE;
    }
}
void state_apply(const struct record *r) {
    if (r->action==VIEWED)
        return;
    struct state s=r->data.state;
    devices[r->target]=s;
    if (places[r->target].kind==LIGHT) timer_apply(r);
    if (r->action==INCIDENT_CLOSE)
        archive[archived++%ARCHIVE]=s;
    if (r->action==OUTCOME) {
        completed+=s.outcome==CONFIRMED;
        failed_commands+=s.outcome!=CONFIRMED;
    }
}
// Stage disjoint transitions, or a single observation and its matching
// confirmation. Flush before re-reading a device or yielding to a client.
static struct record batch[RECORD_LIMIT];
static unsigned staged;
static bool collecting;
static bool flush_states(void) {
    if (!staged) return !gateway_fault;
    unsigned count=staged;
    staged=0;
    if (!commit_records(batch,count)) {
        gateway_fault=true;
        PRINT("Gateway storage failure");
        return false;
    }
    for (unsigned i=0;i<count;i++) {
        const struct state *s=&batch[i].data.state;
        print("Gateway device=%u event=%u health=%u bits=%u incident=%u stage=%u outcome=%u seq=%u",
              s->device,batch[i].action,s->health,s->bits,s->incident,s->stage,s->outcome,s->version);
    }
    return true;
}
static bool save_state(struct state *s,unsigned action,unsigned actor,unsigned station,unsigned op,unsigned edge) {
    s->version=sequence+staged+1;
    struct record row={.action=action,.actor=actor,.station=station,.target=s->device,
                .operation=op,.result=action==OUTCOME && s->outcome!=CONFIRMED ? UNAVAILABLE:SUCCESS,
                .data.alert.snapshot=*s};
    if (places[s->device].kind==METER) {
        unsigned i=(s->device-BASE_PLACES-1)/3;
        row.data.alert.watts=live_power[i].watts;
        row.data.alert.limit=s->bits==2 ? places[s->device].unit:places[s->device].category;
    }
    if (edge) row.data.control.edge=edge;
    batch[staged++]=row;
    return (collecting && staged<RECORD_LIMIT) || flush_states();
}
static bool persist(struct state *s,unsigned action,unsigned actor,unsigned station,unsigned op) {
    return save_state(s,action,actor,station,op,0);
}
static bool update_state(unsigned id,unsigned health,unsigned bits,bool failure) {
    struct state s=devices[id];
    unsigned utc=call(WALL_TIME,0,0);
    if (!failure && health==FRESH && !(places[id].kind==METER && bits==3))
        s.reported=utc;
    if (s.health==health && s.bits==bits && s.failure==failure) {
        devices[id].reported=s.reported;
        return true;
    }
    s.device=id;
    s.health=health;
    s.bits=bits;
    s.failure=failure;
    s.active=fault(id,bits,health,failure);
    unsigned action=STATE_CHANGE;
    if (s.active && (!s.stage || s.stage==RESOLVED)) {
        action=INCIDENT_OPEN;
        s.stage=RAISED;
        s.incident=sequence+staged+1;
        s.created=utc;
        s.operator_id=s.closer=s.cause=0;
    }
    if (s.stage==RAISED || s.stage==ASSIGNED) {
        s.cause|=s.active;
        s.updated=utc;
    }
    return persist(&s,action,0,0,s.active);
}
static bool transition(unsigned id,unsigned health,unsigned bits) {
    return update_state(id,health,bits,false);
}
void controller_failure(unsigned id) {
    update_state(id,devices[id].health,devices[id].bits,true);
}
static void finish(unsigned id,unsigned outcome) {
    struct state s=devices[id];
    s.outcome=outcome;
    if (persist(&s,OUTCOME,s.requester,s.station,s.request) &&
        outcome!=CONFIRMED && places[id].kind>=LIGHT)
        controller_failure(id);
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
        p->serial<=channels[id].serial ||
        (places[id].kind!=METER && !adapters[places[id].adapter].valid(p->bits)))
        return false;
    bool cam=places[id].kind==CAMERA;
    bool power=places[id].kind==METER;
    if (p->length!=(power ? 8:cam && !p->bits ? FRAME_BYTES:0) || p->result>2 ||
        memcmp(p->pixels+p->length,(uint8_t[FRAME_BYTES]){0},FRAME_BYTES-p->length))
        return false;
    uint8_t expected[32];
    tag(p,expected);
    if (crypto_verify32(expected,p->tag))
        return false;
    for (unsigned i=0;i<staged;i++)
        if (batch[i].target==id && !flush_states()) return false;
    struct state *s=devices+id;
    if (p->request || p->result) {
        unsigned observed=places[id].kind==DOOR ? !!(p->bits&LOCKED_BIT):p->bits;
        if (cam || power || !p->result || s->outcome!=PENDING || s->request!=p->request ||
            now()>=channels[id].deadline ||
            (p->result==1 && observed!=s->command))
            return false;
        if (!flush_states()) return false;
    }
    unsigned bits=p->bits;
    if (power) {
        bits=0;
        if (!energy_receive(id,p->bits,p->pixels,&bits)) {
            if (bits==3) {
                channels[id].serial=p->serial;
                transition(id,devices[id].health,3);
            }
            return false;
        }
    }
    if (!transition(id,FRESH,bits))
        return false;
    channels[id].serial=p->serial;
    channels[id].tick=now();
    if (cam && p->length) {
        frames++;
        memcpy(channels[id].pixels,p->pixels,FRAME_BYTES);
    }
    if (p->request) {
        // The authenticated observation and confirmation came in one
        // packet. Preserve both ordered records in one durable write.
        if (p->result==1 && staged==1 && batch[0].action==STATE_CHANGE) {
            struct state result=batch[0].data.state;
            result.outcome=CONFIRMED;
            if (!persist(&result,OUTCOME,result.requester,result.station,result.request) ||
                !flush_states()) return false;
            print("Gateway atomic confirmation device=%u seq=%u",id,result.version);
        } else {
            if (!flush_states()) return false;
            collecting=false;
            finish(id,p->result==1 ? CONFIRMED:REJECTED);
            collecting=true;
        }
    }
    reports++;
    return true;
}
static void disconnect_field(void) {
    if (stream)
        call(SOCK_CLOSE,stream,0);
    stream=have=0;
}
unsigned dispatch_device(unsigned id,unsigned op,unsigned value,uint64_t version,
                        unsigned user,unsigned station,unsigned edge) {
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
    unsigned role=users[user].role;
    unsigned kind=op==SET_LOCK ? DOOR : op==SET_LIGHT || op==RUN_TIMER ? LIGHT :
                  op==ANNOUNCE ? SPEAKER:0;
    unsigned module=kind==DOOR ? DOORS : kind==LIGHT ? LIGHTING : kind==SPEAKER ? PA:INCIDENTS;
    if (!(rights(role,module)&CHANGE))
        return FORBIDDEN;
    if (!registered(id))
        return BAD_FRAME;
    struct state s=devices[id];
    if (kind) {
        if (places[id].kind!=kind || places[id].flags!=OPERABLE) return FORBIDDEN;
        if (!valid_command(id,value)) return BAD_FRAME;
        if (!stream || !channels[id].serial || !fresh(id)) return UNAVAILABLE;
        if (s.version!=version || s.outcome==PENDING) return REPEATED;
        if ((kind==DOOR && (s.bits&OPENED)) || (kind==SPEAKER && s.bits))
            return CONFLICT;
        s.automatic=op==RUN_TIMER;
        s.command=value;
        s.request=sequence+1;
        s.requester=user;
        s.station=station;
        s.outcome=PENDING;
        if (!save_state(&s,REQUESTED,user,station,op,edge))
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
    if (value>1) return BAD_FRAME;
    if (places[id].kind>=METER && !facility_access(role,places[id].kind))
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
    collecting=true;
    for (unsigned i=1;i<=place_count && !gateway_fault;i++) {
        if (!registered(i) || devices[i].suspended)
            continue;
        devices[i].device=i;
        if (devices[i].outcome==PENDING) {
            if (!flush_states()) return;
            collecting=false;
            finish(i,UNCERTAIN);
            if (gateway_fault) return;
            collecting=true;
        }
        if (devices[i].health==FRESH)
            transition(i,LATE,devices[i].bits);
    }
    collecting=false;
    if (!flush_states()) return;
    long n=call(DEVICE_KEY,(long)key,sizeof(key));
    if (n==MISSING)
        return;
    CHECK(n==32);
    listener=call(SOCK_OPEN,0,0);
    CHECK(listener>0 && !call(SOCK_BIND,listener,9000) && !call(SOCK_LISTEN,listener,2));
    started=now();
}
void field_poll(void) {
    if (!listener || gateway_fault)
        return;
    // A sweep describes the state at entry. Do not charge a device
    // for the time spent committing the rest of its own report batch,
    // or let a slow stale transition age every later device in the loop.
    long sweep=now();
    if (!energy_flush()) {
        gateway_fault=true;
        PRINT("Gateway storage failure");
        return;
    }
    if (!stream) {
        long fd=call(SOCK_ACCEPT,listener,0);
        if (fd>0) {
            random_bytes(nonce,sizeof(nonce));
            stream=fd;
            if (call3(SOCK_SEND,fd,(long)nonce,sizeof(nonce))!=sizeof(nonce))
                disconnect_field();
            else {
                last=now();
                energy_reset();
                for (unsigned i=1;i<=place_count;i++)
                    channels[i].serial=0;
                PRINT("Gateway challenge sent");
            }
        }
    }
    // Four bounded reads can drain a full 8-MSS receive window.
    // Preserve any partial tail across polls. Service queued heartbeats
    // before evaluating timeouts after a slow authentication.
    collecting=true;
    for (unsigned i=0;stream && i<4 && !gateway_fault;i++) {
        long n=call3(SOCK_RECV,stream,(long)input+have,sizeof(input)-have);
        if (n==AGAIN)
            break;
        if (n<=0) {
            disconnect_field();
            break;
        }
        have+=n;
        unsigned count=have/sizeof(*input);
        for (unsigned j=0;j<count && !gateway_fault;j++) {
            if (ingest(input+j)) last=now();
            else rejected++;
        }
        have%=sizeof(*input);
        if (count && have) memcpy(input,input+count,have);
    }
    if (!flush_states()) return;
    if (stream && now()-last>2000)
        disconnect_field();
    for (unsigned i=1;i<=place_count && !gateway_fault;i++) {
        if (!registered(i) || devices[i].suspended)
            continue;
        struct state *s=devices+i;
        long age=sweep-(channels[i].tick ? channels[i].tick:started);
        if (s->outcome==PENDING && now()>=channels[i].deadline) {
            if (!flush_states()) return;
            collecting=false;
            finish(i,UNCERTAIN);
            if (gateway_fault) return;
            collecting=true;
        }
        if (age>=3000 && s->health!=DISCONNECTED)
            transition(i,DISCONNECTED,s->bits);
        else if (age>=1000 && s->health==FRESH)
            transition(i,LATE,s->bits);
    }
    collecting=false;
    if (!flush_states()) return;
    poll_timers();
    unsigned elapsed=now()-sweep;
    if (elapsed>poll_max) poll_max=elapsed;
}
