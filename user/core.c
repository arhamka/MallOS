#include "energy.h"
#include "wire.h"
#include "auth.h"
#include "events.h"
#include "permissions.h"
#include "console.h"
#include "preview.h"
#include <string.h>

#define CLIENTS 12
struct client {
    struct wire wire;
    struct session session;
    long last;
    unsigned node, heartbeats, watching[TILES];
    bool stale, subscribed, global;
    uint64_t cursor;
    long checkpoint;
    uint64_t request;
};
static struct client peers[CLIENTS];

static long utc(void) { return call(WALL_TIME, 0, 0); }
static bool reply(struct client *c, unsigned type, struct body b) {
    return enqueue(&c->wire, type, c->request, b);
}
static bool reject(struct client *c, unsigned error) {
    return reply(c, ERROR_MSG, (struct body){.status=error});
}
static bool denied(struct client *c, unsigned code) {
    const struct body *b = &c->wire.decoder.m.b;
    if (!commit(&(struct record){.action=REFUSED,.actor=c->session.user,.station=c->node,
                                .target=(b->op>=GET_PRODUCTS && b->op<=ARCHIVE_PRODUCT) ? 0:b->target,
                                .operation=b->op,.result=code}))
        return reject(c,UNAVAILABLE);
    return reject(c,code);
}
static bool module_request(struct client *c, const struct body *b, bool edit) {
    const struct account *a = &users[c->session.user];
    unsigned mask = rights(a->role,b->value);
    unsigned need = edit ? CHANGE : VIEW;
    if (!(mask & need) || ((mask & OWN) && b->target != a->shop))
        return denied(c,FORBIDDEN);
    if (b->op != GET_PERMISSION)
        return reject(c,UNSUPPORTED);
    return reply(c,RESPONSE,(struct body){.op=GET_PERMISSION,.value=mask,.target=a->shop});
}
static bool enrollment(struct client *c, struct record *r, unsigned enable) {
    unsigned id = r->target;
    if (enable > 1 || id < 2 || id > STATIONS || id == c->node ||
        !stations[id].name[0] || stations[id].enabled == enable)
        return denied(c,CONFLICT);
    r->action = enable ? ENROLLED : REVOKED;
    r->data.device = stations[id];
    r->data.device.enabled = enable;
    if (!commit(r))
        return reject(c,UNAVAILABLE);
    if (enable)
        memcpy(pins[id-1],stations[id].pin,32);
    else
        memset(pins[id-1],0,32);
    print("Registry node=%u enabled=%u",id,enable);
    return reply(c,RESULT,(struct body){.op=SET_ENROLLMENT,.target=id,.value=enable});
}
static void disconnect(struct client *c);
// Available only on an explicitly staged maintenance boot. Neither an ordinary
// bootstrap nor a network packet can supply replacement verifiers.
static bool staged_verifier(unsigned id, struct account *a) {
    struct replacement {
        char name[32];
        uint8_t previous[32], salt[16], hash[32];
    };
    struct {
        char magic[4];
        struct replacement entries[5];
    } batch;
    if (id < 1 || id > 5 || !a->enabled)
        return false;
    struct replacement *p = &batch.entries[id-1];
    bool ok = call(BOOTSTRAP,(long)&batch,sizeof(batch)) == sizeof(batch) &&
              !memcmp(batch.magic,"MPW1",4) && !memcmp(p->name,a->name,sizeof(a->name)) &&
              !crypto_verify32(p->previous,a->hash) && crypto_verify32(p->hash,a->hash) &&
              crypto_verify32(p->hash,(uint8_t[32]){0});
    for (unsigned i=1; ok && i<USERS; i++)
        if (users[i].name[0] && !memcmp(p->salt,users[i].salt,sizeof(a->salt)))
            ok = false;
    if (ok) {
        memcpy(a->salt,p->salt,sizeof(a->salt));
        memcpy(a->hash,p->hash,sizeof(a->hash));
    }
    crypto_wipe(&batch,sizeof(batch));
    return ok;
}
static bool manage(struct client *c, struct body *b) {
    struct account *admin = users+c->session.user;
    if (admin->role != ADMIN || strcmp(b->name,"confirm") || !confirm(c->session.user,b,c->node))
        return denied(c,FORBIDDEN);
    struct record r = {.actor=c->session.user,.station=c->node,.target=b->target,.operation=b->op};
    if (b->op == SET_ENROLLMENT)
        return enrollment(c,&r,b->value);
    if (!b->target || b->target >= USERS || !users[b->target].name[0])
        return denied(c,FORBIDDEN);
    r.action = ACCOUNT;
    r.data.user = users[b->target];
    if (b->op == APPLY_VERIFIER) {
        if (b->value || b->after || !staged_verifier(b->target,&r.data.user))
            return denied(c,FORBIDDEN);
    } else {
        if (b->op != SET_ACCOUNT || b->target == c->session.user ||
            b->after > UINT32_MAX || b->value > 0x105)
            return denied(c,FORBIDDEN);
        r.data.user.role = b->value & 255;
        r.data.user.enabled = b->value >> 8;
        r.data.user.shop = b->after;
        if (!r.data.user.role || r.data.user.role > TENANT ||
            ((r.data.user.role == TENANT) != !!r.data.user.shop))
            return denied(c,FORBIDDEN);
    }
    if (!commit(&r))
        return reject(c,UNAVAILABLE);
    for (unsigned i=0; i<CLIENTS; i++) {
        struct client *other = peers+i;
        if (other->session.user != b->target)
            continue;
        other->subscribed = false;
        if (other == c) {
            if (!invalidate(&c->session,c->node,SESSION_REVOKED))
                return false;
            continue;
        }
        if (!invalidate(&other->session,other->node,SESSION_REVOKED) ||
            !enqueue(&other->wire,EVENT,0,(struct body){.op=SESSION_END,.status=NO_AUTH}))
            disconnect(other);
    }
    return reply(c,RESULT,(struct body){.op=b->op,.target=b->target});
}
// The only export destination is a bounded Core-private MallFS file.
// Commit the grant and exact pixel digest before the journalled replacement.
static bool export_frame(struct client *c,const struct body *q) {
    unsigned user=c->session.user,id=q->target;
    if (!(rights(users[user].role,CCTV)&EXPORT) || !id || id>place_count ||
        places[id].kind!=CAMERA || c->watching[0]!=id)
        return denied(c,FORBIDDEN);
    if (q->value || q->status || q->timestamp || memcmp(q->name,(char[32]){"confirm"},32) ||
        memcmp(q->secret,(char[64]){0},64)) return denied(c,BAD_FRAME);
    if (!sealed || gateway_fault || devices[id].version!=q->after)
        return reject(c,CONFLICT);
    const uint8_t *pixels=frame_bytes(id);
    if (!pixels) return reject(c,UNAVAILABLE);
    static const char header[]="P6\n24 16\n255\n";
    uint8_t file[sizeof(header)-1+6*FRAME_BYTES];
    memcpy(file,header,sizeof(header)-1);
    for (unsigned i=0;i<2*FRAME_BYTES;i++) {
        unsigned rgb=preview_pixel(pixels,i);
        uint8_t *dst=file+sizeof(header)-1+3*i;
        dst[0]=rgb>>16;
        dst[1]=rgb>>8;
        dst[2]=rgb;
    }
    struct record r={.action=VIEWED,.operation=EXPORT_FRAME,.actor=user,.station=c->node,.target=id};
    digest(file,sizeof(file),r.data.raw);
    if (!commit(&r)) return reject(c,UNAVAILABLE);
    long fd=open_file("/data/frame.ppm",F_CREATE|F_WRITE);
    if (fd<0) return reject(c,UNAVAILABLE);
    struct info meta;
    bool ok=!stat_file(fd,&meta) && (!meta.size || meta.size==sizeof(file)) &&
            write_file(fd,file,sizeof(file))==sizeof(file);
    if (close_file(fd) || !ok) return reject(c,UNAVAILABLE);
    print("Core exported camera=%u audit=%u",id,(unsigned)r.seq);
    return reply(c,RESULT,(struct body){.op=EXPORT_FRAME,.target=id,.after=r.seq});
}
static bool visible_place(unsigned role,unsigned id) {
    unsigned kind=places[id].kind;
    return kind<CAMERA || (kind>=METER ? facility_access(role,kind) :
                           (rights(role,kind==CAMERA ? CCTV:DOORS)&VIEW));
}
static bool catalog(struct client *c,const struct body *q) {
    unsigned user=c->session.user, role=users[user].role;
    unsigned op=q->op, id=q->target;
    if (!sealed || gateway_fault)
        return reject(c,UNAVAILABLE);
    if ((op==WATCH ? q->value>=TILES:q->value!=0) || q->after || q->status || q->timestamp)
        return denied(c,BAD_FRAME);
    struct body b={.op=op,.after=sequence,.timestamp=utc()};
    if (op==WATCH) {
        if (!(rights(role,CCTV)&VIEW) || id>place_count || (id && places[id].kind!=CAMERA))
            return denied(c,FORBIDDEN);
        if (id && c->watching[q->value]!=id &&
            !commit(&(struct record){.action=VIEWED,.target=id,.operation=op,.actor=user,.station=c->node}))
            return reject(c,UNAVAILABLE);
        c->watching[q->value]=id;
        b.status=q->value;
        b.target=id;
        const uint8_t *image=frame_bytes(id);
        if (image) {
            b.value=FRAME_BYTES;
            b.timestamp=devices[id].reported;
            memcpy(b.data,image,FRAME_BYTES);
        }
        return reply(c,DATA_PAGE,b);
    }
    if (op!=GET_PLAN && role==TENANT)
        return denied(c,FORBIDDEN);
    unsigned count=op==GET_HISTORY ? (archived<ARCHIVE ? archived:ARCHIVE) : place_count;
    if (id>count)
        return denied(c,BAD_FRAME);
    if (op==GET_DEVICES)
        for (unsigned i=0;i<CLIENTS;i++)
            b.status+=peers[i].node && !peers[i].stale;
    while (id<count && b.value<4) {
        unsigned i=++id;
        if (op==GET_HISTORY)
            i=archive[(archived-id)%ARCHIVE].device;
        if (!visible_place(role,i))
            continue;
        if (op==GET_PLAN)
            memcpy(b.data+b.value++*sizeof(struct place),places+i,sizeof(struct place));
        else if (places[i].kind>=CAMERA) {
            struct state s=op==GET_HISTORY ? archive[(archived-id)%ARCHIVE]:devices[i];
            if (role==FACILITIES && places[i].kind==DOOR && (s.cause & ~UNREACHABLE)) {
                if (op==GET_HISTORY)
                    continue;
                s.cause=s.stage=s.active=0;
                s.incident=s.created=s.updated=0;
            }
            if (role==FACILITIES && places[i].kind==DOOR)
                s.requester=s.operator_id=s.closer=s.station=0;
            memcpy(b.data+b.value++*sizeof(s),&s,sizeof(s));
        }
    }
    b.target=id<count ? id:0;
    return reply(c,DATA_PAGE,b);
}
static bool members(struct client *c,const struct body *q) {
    if (users[c->session.user].role!=ADMIN) return denied(c,FORBIDDEN);
    if (q->target>=MEMBER_LIMIT || q->value || q->timestamp || q->after || q->status)
        return denied(c,BAD_FRAME);
    struct body b={.op=GET_MEMBERS,.after=sequence,.timestamp=utc()};
    unsigned i=q->target;
    while (i<MEMBER_LIMIT && b.value<3) {
        unsigned slot=i++;
        struct member m={0};
        if (slot<USERS) {
            const struct account *a=users+slot;
            if (!a->name[0]) continue;
            m=(struct member){.id=slot,.role=a->role,.shop=a->shop,.enabled=a->enabled,
                .last=a->login,.status=a->locked>b.timestamp};
            memcpy(m.name,a->name,sizeof(m.name));
        } else {
            unsigned node=slot-USERS+1;
            const struct station *d=stations+node;
            if (!d->name[0]) continue;
            m=(struct member){.id=node,.station=1,.role=d->role,.enabled=d->enabled,.last=d->seen};
            memcpy(m.name,d->name,sizeof(m.name));
            for (unsigned k=0;k<CLIENTS;k++)
                if (peers[k].node==node) {
                    m.status=peers[k].stale ? LATE:FRESH;
                    m.user=peers[k].session.user;
                }
        }
        memcpy(b.data+sizeof(m)*b.value++,&m,sizeof(m));
    }
    b.target=i<MEMBER_LIMIT ? i:0;
    return reply(c,DATA_PAGE,b);
}
static bool handle(struct client *c, struct message *m) {
    struct body *b = &m->b;
    if (m->h.correlation <= c->request)
        return false;
    c->request = m->h.correlation;
    struct session *s = &c->session;
    int error = allowed(m->h.type, c->node != 0, s->user != 0);
    if (!error && m->h.type != HELLO && m->h.type != AUTH &&
        (m->h.type != HEARTBEAT || s->user))
        error = authorize(s,b);
    if (error)
        return denied(c, error);
    switch (m->h.type) {
    case HELLO:
        if (b->target != c->wire.tls.verify.peer || b->target < 2 ||
            b->target > STATIONS || !stations[b->target].enabled)
            return denied(c, UNENROLLED);
        for (unsigned i = 0; i < CLIENTS; i++)
            if (peers[i].node == b->target)
                return denied(c, CONFLICT);
        if (!commit(&(struct record){.action=ONLINE_EVENT,.station=b->target}))
            return false;
        c->node = b->target;
        c->checkpoint = c->last = now();
        print("Core online node=%u", c->node);
        return reply(c, ACK, (struct body){.target=c->node,.timestamp=utc()});
    case AUTH: {
        if (b->op != LOGIN)
            return reject(c,UNSUPPORTED);
        c->subscribed = false;
        memset(c->watching,0,sizeof(c->watching));
        int rc = authenticate(s,c->node,b);
        field_poll();
        c->last = now();
        if (rc)
            return reject(c,rc);
        struct body result = {.op=LOGIN,.target=users[s->user].shop,.value=users[s->user].role,
                              .timestamp=utc(),.after=sequence};
        memcpy(result.session,s->token,32);
        return reply(c,RESULT,result);
    }
    case SUBSCRIBE:
    case SYNC_REQ: {
        bool global = b->value == 1;
        if (b->value > 1 || (global && users[s->user].role != ADMIN))
            return denied(c,FORBIDDEN);
        if (b->after > sequence)
            return reject(c,CONFLICT);
        if (m->h.type == SUBSCRIBE) {
            c->subscribed = true;
            c->global = global;
            c->cursor = b->after;
            return reply(c,ACK,(struct body){.op=SUBSCRIBE,.after=sequence,.status=extended,.value=sealed && field_listener_enabled()});
        }
        struct body event;
        uint64_t cursor = b->after;
        if (!next_event_after(&event,&cursor,c->node,s->user,global))
            event = (struct body){.op=CAUGHT_UP,.after=sequence,.timestamp=utc()};
        return reply(c,SYNC_RESP,event);
    }
    case COMMAND:
        if (c->stale && b->op!=LOGOUT) return reject(c,UNAVAILABLE);
        s->active = now();
        if (b->op==EXPORT_FRAME) return export_frame(c,b);
        if (b->op>=CREATE_PRODUCT && b->op<=ARCHIVE_PRODUCT) {
            unsigned id=0,rc=change_stock(b,s->user,c->node,&id);
            return rc ? denied(c,rc) : reply(c,RESULT,(struct body){.op=b->op,.target=id,.after=sequence});
        }
        if (b->op==EDIT_SHOP) {
            unsigned rc=edit_listing(b,s->user,c->node);
            return rc ? denied(c,rc) : reply(c,RESULT,(struct body){.op=b->op,.target=b->target,.after=sequence});
        }
        if ((b->op>=SET_LOCK && b->op<=SET_DEVICE) || b->op==SET_LIGHT || b->op==ANNOUNCE) {
            if (strcmp(b->name,"confirm") || b->secret[0] || b->timestamp || b->status)
                return denied(c,BAD_FRAME);
            if (gateway_fault)
                return reject(c,UNAVAILABLE);
            unsigned rc=dispatch_device(b->target,b->op,b->value,b->after,s->user,c->node,0);
            if (rc)
                return denied(c,rc);
            return reply(c,RESULT,(struct body){.op=b->op,.target=b->target,.after=sequence});
        }
        if (b->op==SET_TIMER || b->op==RESUME_TIMER) {
            if (strcmp(b->name,"confirm") || b->secret[0]) return denied(c,BAD_FRAME);
            if (gateway_fault) return reject(c,UNAVAILABLE);
            unsigned rc=edit_timer(b,s->user,c->node);
            if (rc) return denied(c,rc);
            return reply(c,RESULT,(struct body){.op=b->op,.target=b->target,.after=sequence});
        }
        if (b->op == SET_ACCOUNT || b->op == SET_ENROLLMENT || b->op == APPLY_VERIFIER)
            return manage(c,b);
        if (b->op == EDIT_MODULE)
            return module_request(c,b,true);
        if (b->op == LOGOUT) {
            c->subscribed = false;
            bool ok = invalidate(s,c->node,SIGNED_OUT);
            return ok ? reply(c,RESULT,(struct body){.op=LOGOUT}) : reject(c,UNAVAILABLE);
        }
        return reject(c,UNSUPPORTED);
    case QUERY:
        // Automatic refreshes must never keep an idle session alive.
        if (b->op==GET_MEMBERS) return members(c,b);
        if (b->op==GET_ACTIVITY) {
            struct body data={.op=b->op,.after=sequence,.timestamp=utc()};
            unsigned rc=activity_page(b,&data,s->user);
            return rc ? denied(c,rc):reply(c,DATA_PAGE,data);
        }
        if (b->op==GET_PRODUCTS || b->op==GET_MOVES) {
            struct body data={.op=b->op,.after=sequence,.timestamp=utc()};
            unsigned rc=stock_page(b,&data,s->user);
            return rc ? denied(c,rc):reply(c,DATA_PAGE,data);
        }
        if (b->op==GET_SHOPS) {
            struct body data={.op=b->op,.after=sequence,.timestamp=utc()};
            unsigned rc=directory_page(b,&data,s->user);
            return rc ? denied(c,rc):reply(c,DATA_PAGE,data);
        }
        if (b->op==GET_TIMERS) {
            if (!(rights(users[s->user].role,LIGHTING)&VIEW)) return denied(c,FORBIDDEN);
            if (!extended || gateway_fault) return reject(c,UNAVAILABLE);
            struct body data={.op=GET_TIMERS,.after=sequence,.timestamp=utc()};
            unsigned error=timer_page(b,&data);
            return error ? reject(c,error) : reply(c,DATA_PAGE,data);
        }
        if (b->op==GET_ENERGY) {
            if (!facility_access(users[s->user].role,METER))
                return denied(c,FORBIDDEN);
            if (!extended || gateway_fault) return reject(c,UNAVAILABLE);
            struct body data={.op=GET_ENERGY,.after=sequence,.timestamp=utc()};
            unsigned error=energy_query(b,&data);
            return error ? reject(c,error) : reply(c,DATA_PAGE,data);
        }
        if (b->op>=GET_PLAN && b->op<=WATCH)
            return catalog(c,b);
        s->active = now();
        if (b->op == GET_AUDIT) {
            if (users[s->user].role != ADMIN)
                return denied(c,FORBIDDEN);
            struct entry e;
            if (!audit_lookup(b->after,&e))
                return denied(c,CONFLICT);
            if (!commit(&(struct record){.action=AUDIT_READ,.actor=s->user,.station=c->node,
                                         .target=e.seq,.operation=GET_AUDIT}))
                return reject(c,UNAVAILABLE);
            if (e.action>=PRODUCT_ADD && e.action<=PRODUCT_ARCHIVE)
                return reply(c,RESPONSE,(struct body){.after=e.seq,.timestamp=e.time,.detail="Private activity"});
            struct body row = event_data(&e);
            // Two decimal identifiers, no private mutation or session bytes.
            char *end = decimal(row.name,e.target);
            *end++ = '/';
            decimal(end,e.operation);
            return reply(c,RESPONSE,row);
        }
        if (b->op == GET_PERMISSION || b->op == VIEW_MODULE)
            return module_request(c,b,false);
        if (b->op != GET_STATUS)
            return reject(c,UNSUPPORTED);
        return reply(c,RESPONSE,(struct body){.op=GET_STATUS,.target=users[s->user].shop,
                     .value=users[s->user].role,.timestamp=utc(),.after=sequence});
    case HEARTBEAT:
        // A bare keepalive never resets inactivity. authorize() and
        // expired() have already checked this same session and its lease.
        if (b->op==USER_ACTIVE) {
            if (!s->user) return reject(c,NO_AUTH);
            if (!c->stale) s->active=now();
        }
        if (c->stale)
            print("Core recovered node=%u",c->node);
        c->stale = false;
        c->last = now();
        stations[c->node].seen = utc();
        if (c->last-c->checkpoint >= 60*500) {
            if (!commit(&(struct record){.station=c->node,.action=SEEN}))
                return false;
            c->checkpoint = c->last;
        }
        return reply(c, HEARTBEAT, (struct body){.timestamp=utc(),.value=++c->heartbeats});
    default:
        return reject(c, UNSUPPORTED);
    }
}
static void disconnect(struct client *c) {
    if (!c->node && c->wire.tls.verify.error &&
        !commit(&(struct record){.action=INVALID_PEER,.result=UNENROLLED}))
        PRINT("MallDB unavailable");
    if (c->node) {
        if (!commit(&(struct record){.action=OFFLINE_EVENT,.station=c->node}))
            PRINT("MallDB unavailable");
        print("Core offline node=%u", c->node);
    }
    invalidate(&c->session,c->node,LOST);
    drop(&c->wire);
    crypto_wipe(c, sizeof(*c));
}
static bool step(struct client *c) {
    if (c->node && !stations[c->node].enabled) {
        invalidate(&c->session,c->node,SESSION_REVOKED);
        return false;
    }
    if (c->node && !c->stale && now()-c->last > interval*2*500) {
        c->stale = true;
        print("Core stale node=%u",c->node);
    }
    if (now()-c->last > interval*6*500 || !pump(&c->wire))
        return false;
    if (expired(&c->session)) {
        c->subscribed = false;
        if (!invalidate(&c->session,c->node,TIMED_OUT_EVENT) ||
            !enqueue(&c->wire,EVENT,0,(struct body){.op=SESSION_END,.status=EXPIRED}))
            return false;
    }
    if (c->subscribed && c->session.user && c->wire.queued < 1024) {
        struct body event;
        if (next_event_after(&event,&c->cursor,c->node,c->session.user,c->global) &&
            !enqueue(&c->wire,EVENT,0,event))
            return false;
    }
    for (unsigned i = 0; i < 4; i++) {
        int n = receive(&c->wire);
        if (n < 0) return false;
        if (!n) break;
        struct message *m = &c->wire.decoder.m;
        bool ok = handle(c, m);
        crypto_wipe(m, sizeof(*m));
        if (!ok)
            return false;
    }
    // Give completed responses a nonblocking transmit opportunity before
    // the next peer or field sweep can enter another synchronous journal write.
    return !c->wire.queued || pump(&c->wire);
}
void application(long id) {
    CHECK(id == 1 && load_identity(id));
    if (!database()) {
        PRINT("MallDB rejected, listener disabled");
        for (;;)
            delay(500);
    }
    graphics();
    CHECK(call(RUNTIME_STATS,0,0) == BAD_ADDRESS);
    CHECK(auth_init());
    field_start();
    long listener = listen_core();
    CHECK(listener > 0);
    PRINT("Core listening 10.77.0.1 port 8443");
    unsigned high = 0;
    long next_report = 0;
    for (;;) {
        field_poll();
        long fd = call(SOCK_ACCEPT, listener, 0);
        unsigned active = 0, secure = 0, sessions = 0, stale = 0;
        for (unsigned i=0; i<CLIENTS; i++) {
            struct client *c = peers+i;
            if (!c->wire.tls.fd && fd > 0) {
                c->last = now();
                if (!tls_start(&c->wire.tls, fd))
                    disconnect(c);
                fd = 0;
            }
            if (c->wire.tls.fd && !step(c))
                disconnect(c);
            active += !!c->node;
            secure += c->wire.tls.ready;
            sessions += !!c->session.user;
            stale += c->node && c->stale;
        }
        if (fd > 0)
            call(SOCK_CLOSE, fd, 0);
        if (active > high) {
            high = active;
            print("Core concurrent=%u", high);
        }
        if (now() >= next_report) {
            unsigned subscriptions=0,views=0,lag=0,queued=0;
            for (unsigned j=0;j<CLIENTS;j++) {
                subscriptions+=peers[j].subscribed && peers[j].session.user;
                queued+=peers[j].wire.queued;
                if (peers[j].subscribed && peers[j].session.user && sequence-peers[j].cursor>lag)
                    lag=sequence-peers[j].cursor;
                for (unsigned k=0;k<TILES;k++)
                    views+=peers[j].watching[k] && peers[j].session.user;
            }
            show_console(secure,active-stale,sessions,stale,subscriptions,views,queued,lag);
            if (sealed) print("Field reports=%u rejected=%u frames=%u",reports,rejected,frames);
            next_report = now()+500;
        }
        delay(1);
    }
}
