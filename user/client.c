#include "client.h"
#include "wire.h"
#include "db.h"
#include <string.h>

struct connection client;
static struct wire stream;
static uint8_t token[32];
static char previous[32];
static uint64_t cursor, response;
// A delayed channel retains the current TLS connection. No token ever
// crosses a connection boundary. Only a new, correlated probe can unfreeze it.
static uint64_t outstanding;
static long sent_at,prior_beat;
static bool enabled,hello,changed,leaving,activity,checking,reconnecting,resync;
void client_activity(void) {
    if (client.live && client.role && !client.stale && !leaving) activity=true;
}
static long last, due, retry, backoff = 250;

static void send_request(unsigned type,struct body b);
struct mall_cache mall;
struct place places[MAX_PLACES+1];
unsigned place_count;
static unsigned page,index_at,reading,slot,history_index;
static uint64_t page_request;
static long refresh,preview;
static bool registry_open;
static unsigned member_count;
static long registry_due;
static unsigned audit_target;
void need_registry(bool open) {
    registry_open=open;
    registry_due=0;
    audit_target=0;
}
void read_audit(unsigned seq) {
    if (seq && seq<=mall.watermark) audit_target=seq;
}
static bool dirty,shops_dirty,activity_dirty,activity_open;
static unsigned bucket,backfill,activity_count;
static long next_sample;
static struct activity staging[ACTIVITY_LIMIT];

void need_activity(bool enabled) {
    activity_open=enabled;
    activity_dirty|=enabled;
}
static void clear_mall(void) {
    need_registry(false);
    crypto_wipe(&mall,sizeof(mall));
    crypto_wipe(places,sizeof(places));
    page=index_at=reading=slot=history_index=place_count=0;
    page_request=refresh=preview=0;
    dirty=shops_dirty=activity_open=activity_dirty=false;
    bucket=backfill=activity_count=0;
    next_sample=0;
    crypto_wipe(staging,sizeof(staging));
}
void watch_camera(unsigned slot,unsigned id) {
    struct preview_tile *tile=mall.tiles+slot;
    if (tile->desired==id)
        return;
    tile->desired=id;
    tile->frame_id=0;
    preview=0;
}
void send_change(struct body b) {
    if (!mall.ready || mall.pending || leaving || client.stale)
        return;
    mall.pending=true;
    mall.notice="Awaiting Core";
    send_request(COMMAND,b);
    crypto_wipe(&b,sizeof(b));
}
void change_device(unsigned id,unsigned version,unsigned op,unsigned value) {
    send_change((struct body){.op=op,.target=id,.after=version,.value=value,.name="confirm"});
}
static void fetch(void) {
    if (!mall.enabled || !client.live || (client.stale && !resync) || leaving || page_request)
        return;
    long t=now();
    if (!page && registry_open && client.role==ADMIN) {
        if (audit_target) {
            reading=GET_AUDIT;
            page_request=stream.sequence+1;
            send_request(QUERY,(struct body){.op=GET_AUDIT,.after=audit_target});
            audit_target=0;
            return;
        }
        if (t>=registry_due) {
            member_count=0;
            page=GET_MEMBERS;
        }
    }
    if (!page && (dirty || t>=refresh) && (mall.extended || client.role!=TENANT)) {
        dirty=false;
        page=client.role==TENANT ? GET_PRODUCTS:GET_DEVICES;
        if (shops_dirty && mall.extended) {
            page=GET_SHOPS;
            shops_dirty=false;
        }
    }
    if (!page && activity_open && activity_dirty && client.role!=TENANT) {
        activity_count=0;
        activity_dirty=false;
        mall.loading_activity=true;
        page=GET_ACTIVITY;
    }
    bool frame=false;
    for (unsigned j=1;j<=TILES;j++) {
        unsigned k=(slot+j)%TILES;
        const struct preview_tile *tile=mall.tiles+k;
        if (tile->desired!=tile->subscribed || (tile->desired && t>=preview)) {
            slot=k;
            frame=true;
            break;
        }
    }
    if (!frame && !page && (!bucket || t<next_sample))
        return;
    reading=frame ? WATCH:page ? page:GET_ENERGY;
    page_request=stream.sequence+1;
    bool stock=reading==GET_PRODUCTS || reading==GET_MOVES;
    send_request(QUERY,(struct body){.op=reading,
        .target=frame ? mall.tiles[slot].desired:stock ? client.shop:page ? index_at:bucket,
        .value=frame ? slot:stock ? index_at:0});
}
static void recovered(void) {
    checking=reconnecting=resync=client.stale=false;
    client.status="Core online";
    changed=true;
    PRINT("MallShell recovered");
}
static void finish_cycle(void) {
    if (resync) recovered();
    if (!mall.ready) print("MallShell plan synced through=%u",place_count);
    if (client.role==TENANT && !mall.ready) print("Inventory synced unit=%u products=%u",client.shop,mall.products);
    changed |= !mall.ready;
    mall.ready=true;
    page=index_at=0;
    refresh=now()+500;
}
static bool extension_page(const struct body *b) {
    unsigned count=b->value;
    if (page) mall.server_time=b->timestamp;
    if (reading==GET_ENERGY) {
        if (count!=AREAS || b->status>=256 || (bucket && !page && b->target>=bucket))
            return false;
        struct interval_sample *s=page ? &mall.power:mall.samples+bucket%ENERGY_SLOTS;
        bool live=page!=0;
        changed|=live || !b->target || !(bucket%16);
        s->number=live ? b->target:bucket;
        s->time=b->timestamp;
        s->mask=b->status;
        memcpy(s->power,b->data,sizeof(s->power));
        // Fill history opportunistically, one reply at a time. Live refresh
        // and heartbeat work always take precedence over older samples.
        if (live) {
            if (b->target && mall.samples[b->target%ENERGY_SLOTS].number!=b->target) {
                if (bucket && !backfill && bucket!=b->target) backfill=bucket;
                bucket=b->target;
            }
            finish_cycle();
        } else {
            next_sample=now()+25;
            bucket=b->target;
            if (bucket && mall.samples[bucket%ENERGY_SLOTS].number==bucket) {
                bucket=backfill;
                backfill=0;
            }
            if (!bucket) changed=true;
        }
        return true;
    }
    if (reading==GET_MEMBERS) {
        if (client.role!=ADMIN || b->value>3 || member_count+count>MEMBER_LIMIT ||
            (b->target && (b->target<=index_at || b->target>=MEMBER_LIMIT))) return false;
        for (unsigned i=0;i<count;i++) {
            struct member m;
            memcpy(&m,b->data+sizeof(m)*i,sizeof(m));
            if (m.name[31] || m.station>1 || m.role>TENANT || m.status>LATE) return false;
            mall.members[member_count++]=m;
        }
        index_at=b->target;
        if (!index_at) {
            if (!mall.members_count) print("Registry entries=%u",member_count);
            mall.members_count=member_count;
            page=0;
            changed=true;
            registry_due=now()+750;
        }
        return true;
    }
    if (reading==GET_ACTIVITY) {
        if (count>6 || count+activity_count>ACTIVITY_LIMIT || (b->target && !count)) return false;
        for (unsigned j=0;j<count;j++) {
            struct activity a;
            memcpy(&a,b->data+j*sizeof(a),sizeof(a));
            if (!a.seq || (activity_count && a.seq>=staging[activity_count-1].seq) ||
                a.device>place_count || (a.device && places[a.device].kind<CAMERA) ||
                a.health>DISCONNECTED || a.stage>RESOLVED || a.outcome>UNCERTAIN) return false;
            staging[activity_count++]=a;
        }
        index_at=b->target;
        if (!index_at) {
            memcpy(mall.activity,staging,activity_count*sizeof(*staging));
            mall.activities=activity_count;
            mall.activity_full=b->status;
            mall.loading_activity=false;
            changed=true;
            page=0;
        }
        return true;
    }
    if (b->target && b->target<=index_at) return false;
    if (reading==GET_SHOPS) {
        if (count>3 || b->target>MAX_PLACES) return false;
        for (unsigned i=0;i<count;i++) {
            struct listing l;
            memcpy(&l,b->data+i*sizeof(l),sizeof(l));
            if (!l.id || l.id>place_count || places[l.id].kind!=SHOP || l.contact[39]) return false;
            mall.shops[l.id]=l;
        }
    } else if (reading==GET_TIMERS) {
        if (count>4 || index_at+count>AREAS) return false;
        for (unsigned i=0;i<count;i++) {
            struct schedule t;
            memcpy(&t,b->data+i*sizeof(t),sizeof(t));
            if (t.device>place_count || places[t.device].kind!=LIGHT || t.result>UNCERTAIN) return false;
            if (mall.timers[t.device].version!=t.version) {
                changed=true;
                print("MallShell rule device=%u version=%u manual=%u enabled=%u",
                      t.device,t.version,t.manual,t.enabled);
            }
            mall.timers[t.device]=t;
        }
    } else if (reading==GET_PRODUCTS) {
        if (count>2 || index_at+count>PRODUCT_LIMIT || b->status!=client.shop) return false;
        for (unsigned i=0;i<count;i++) {
            struct product p;
            memcpy(&p,b->data+i*sizeof(p),sizeof(p));
            if (p.shop!=client.shop || !valid_product(&p) || p.status>RETIRED ||
                p.id!=(client.shop-1)*PRODUCT_LIMIT+index_at+i+1) return false;
            changed|=mall.items[index_at+i].version!=p.version;
            mall.items[index_at+i]=p;
        }
        if (!b->target) mall.products=index_at+count;
    } else if (reading==GET_MOVES) {
        if (count>6 || index_at+count>MOVEMENTS || b->status!=client.shop) return false;
        memcpy(mall.moves+index_at,b->data,count*sizeof(struct movement));
        if (!b->target) mall.movements=index_at+count;
    } else return false;
    index_at=b->target;
    if (!index_at) {
        if (page==GET_SHOPS) {
            changed=true;
            page=client.role==TENANT ? GET_PRODUCTS:GET_DEVICES;
        } else if (page==GET_PRODUCTS) page=GET_MOVES;
        else if (page==GET_TIMERS) page=GET_ENERGY;
        else finish_cycle();
    }
    return true;
}
static bool received_page(struct body *b) {
    mall.watermark=b->after;
    if (!mall.enabled || b->op!=reading)
        return false;
    if (b->op==WATCH) {
        if (b->target>MAX_PLACES || (b->value && b->value!=FRAME_BYTES))
            return false;
        if (b->status!=slot)
            return false;
        struct preview_tile *tile=mall.tiles+slot;
        tile->subscribed=b->target;
        preview=now()+(mall.tiles[1].desired ? 92:300);
        if (tile->subscribed==tile->desired) {
            unsigned frame_id=b->value ? tile->subscribed:0;
            changed |= tile->frame_id!=frame_id || (frame_id && (tile->stamp!=b->timestamp ||
                       memcmp(tile->image,b->data,FRAME_BYTES)));
            tile->frame_id=frame_id;
            tile->received=now();
            tile->stamp=b->timestamp;
            memcpy(tile->image,b->data,FRAME_BYTES);
        }
        return true;
    }
    if (mall.extended && reading>=GET_ENERGY) return extension_page(b);
    if (b->value>4 || b->target>MAX_PLACES || (b->target && b->target<=index_at))
        return false;
    mall.server_time=b->timestamp;
    for (unsigned j=0;j<b->value;j++) {
        if (page==GET_PLAN) {
            struct place p;
            memcpy(&p,b->data+j*sizeof(p),sizeof(p));
            if (!p.id || p.id>MAX_PLACES || p.id<=place_count || p.floor>=p.id || p.zone>=p.id ||
                p.kind<MALL || p.kind>SPEAKER || p.name[23] || (p.kind!=METER && p.category>5) ||
                p.x+p.w>PLAN_WIDTH || p.y+p.h>PLAN_HEIGHT)
                return false;
            places[p.id]=p;
            place_count=p.id;
        } else {
            struct state s;
            memcpy(&s,b->data+j*sizeof(s),sizeof(s));
            unsigned id=s.device;
            if (!id || id>place_count || places[id].kind<CAMERA || s.health>DISCONNECTED ||
                s.stage>RESOLVED || s.outcome>UNCERTAIN)
                return false;
            if (page==GET_HISTORY) {
                if (history_index>=ARCHIVE)
                    return false;
                mall.history[history_index++]=s;
            } else {
                if (mall.devices[id].version!=s.version) {
                    changed |= mall.ready;
                    print("MallShell state device=%u version=%u health=%u bits=%u incident=%u stage=%u outcome=%u",
                          id,s.version,s.health,s.bits,s.incident,s.stage,s.outcome);
                    for (unsigned k=0;k<TILES;k++)
                        if (id==mall.tiles[k].desired && (s.bits || s.health!=FRESH))
                            mall.tiles[k].frame_id=0;
                }
                mall.devices[id]=s;
            }
        }
    }
    if (page==GET_DEVICES) {
        changed |= mall.ready && mall.presence!=b->status;
        mall.presence=b->status;
    }
    index_at=b->target;
    if (index_at)
        return true;
    if (page==GET_PLAN && mall.extended) page=GET_SHOPS;
    else if (page==GET_PLAN && client.role!=5)
        page=GET_DEVICES;
    else if (page==GET_DEVICES) {
        page=GET_HISTORY;
        history_index=0;
    } else {
        mall.history_count=history_index;
        if (mall.extended && facility_access(client.role,METER)) page=GET_TIMERS;
        else finish_cycle();
    }
    return true;
}
static void reset_session(void) {
    clear_mall();
    activity=resync=false;
    crypto_wipe(token,sizeof(token));
    crypto_wipe(client.name,sizeof(client.name));
    crypto_wipe(client.feed,sizeof(client.feed));
    client.role = client.shop = 0;
    leaving = client.busy = client.live = false;
    changed = true;
}
static void offline(const char *reason) {
    if (client.secure)
        PRINT("MallShell offline");
    drop(&stream);
    reset_session();
    response = outstanding = 0;
    prior_beat=0;
    checking=reconnecting=false;
    hello = client.secure = client.stale = false;
    client.status = "Core offline";
    client.notice = reason;
    retry = now()+backoff;
    if (backoff < 4000)
        backoff *= 2;
}
void client_start(unsigned node) {
    client.node = node;
    enabled = node > 1 && load_identity(node);
    client.status = enabled ? "Connecting" : "Network not configured";
    if (node && !enabled)
        client.notice = "Workstation identity unavailable.";
}
static void send_request(unsigned type, struct body b) {
    memcpy(b.session,token,sizeof(token));
    if (!enqueue(&stream,type,stream.sequence+1,b))
        offline("Connection busy. Retrying.");
    crypto_wipe(&b,sizeof(b));
}
void sign_in(const char *name, const char *password) {
    if (client.busy || client.role)
        return;
    if (!client.secure || client.stale) {
        if (!client.notice)
            client.notice = "Core Server unavailable.";
        PRINT("Login unavailable");
        return;
    }
    struct body b = {.op=LOGIN};
    if (strlen(name) >= sizeof(b.name) || strlen(password) >= sizeof(b.secret)) {
        client.notice = "Username or password too long.";
        return;
    }
    memcpy(b.name,name,strlen(name));
    memcpy(b.secret,password,strlen(password));
    memcpy(client.name,b.name,sizeof(client.name));
    client.notice = "Verifying credentials...";
    client.busy = true;
    send_request(AUTH,b);
    crypto_wipe(&b,sizeof(b));
}
void sign_out(void) {
    if (!client.role || leaving)
        return;
    cursor = 0;
    crypto_wipe(previous,sizeof(previous));
    leaving = client.busy = changed = true;
    send_request(COMMAND,(struct body){.op=LOGOUT});
}
static void event(const struct body *b) {
    if (!client.role || leaving || b->after <= cursor)
        return;
    cursor = b->after;
    dirty=activity_dirty=true;
    shops_dirty|=b->op==SHOP_EDIT || b->op==ACCOUNT || b->op==SNAPSHOT;
    if (b->op == SNAPSHOT)
        memset(client.feed,0,sizeof(client.feed));
    memmove(client.feed+1,client.feed,4*sizeof(*client.feed));
    struct update *u = client.feed;
    *u = (struct update){cursor,b->target,b->timestamp,{0}};
    memcpy(u->text,b->detail,sizeof(u->text));
    print("MallShell event=%u source=%u action=%u",u->number,u->station,b->op);
    changed = true;
}
static void sync_from(unsigned type) {
    send_request(type,(struct body){.after=cursor,.value=client.role == 1});
}
static bool process(struct message *m) {
    struct body *b = &m->b;
    unsigned type = m->h.type;
    if (type == EVENT) {
        if (m->h.correlation || !client.secure)
            return false;
        if (b->op == SESSION_END) {
            reset_session();
            if (b->status == EXPIRED) {
                client.notice = "Session expired. Log in again.";
                PRINT("MallShell expired");
            } else {
                client.notice = "Access changed. Log in again.";
                PRINT("MallShell revoked");
            }
        } else
            event(b);
        return true;
    }
    if (m->h.correlation != ++response || response > stream.sequence)
        return false;
    last = now();
    bool probe=outstanding && response==outstanding;
    if (probe) outstanding=0;
    if (probe && type!=HEARTBEAT && type!=ERROR_MSG) return false;
    if (!client.secure) {
        if (type != ACK || b->target != client.node) {
            offline(b->status == UNENROLLED ? "Workstation revoked or not enrolled." :
                    b->status == CONFLICT ? "Workstation already connected." :
                                            "Check workstation enrollment.");
            return true;
        }
        client.secure = changed = true;
        client.status = "Core online";
        client.notice = NULL;
        client.beats = 0;
        due = now()+1000;
        backoff = 250;
        PRINT("MallShell secure");
        return true;
    }
    if (type == HEARTBEAT) {
        client.beats = b->value;
        if (!probe) return false;
        long sent=sent_at;
        print("Link interval=%u rtt=%u queued=%u",(unsigned)(prior_beat ? sent-prior_beat:0),
              (unsigned)(now()-sent),stream.queued);
        prior_beat=sent;
        changed |= client.role && !mall.enabled;
        if (client.stale && !resync) {
            // First delayed reply can be old. Require a round trip started
            // after noticing the gap, with the current session, under 4 s.
            if (!checking || now()-sent>=2000) due=now();
            else if (!client.role || !mall.enabled) recovered();
            else if (!leaving && !page_request) {
                // Same TLS stream retains ordered event delivery. Re-read
                // authorized pages and current preview slots before enabling commands.
                page=!mall.ready ? GET_PLAN:mall.extended ? GET_SHOPS:GET_DEVICES;
                if (!mall.ready) place_count=0;
                index_at=history_index=0;
                registry_due=preview=0;
                activity_dirty=true;
                resync=true;
            }
        }
        return true;
    }
    if (leaving && (type==DATA_PAGE || (type==RESULT && b->op!=LOGOUT) || type==ERROR_MSG))
        return type!=ERROR_MSG || m->h.correlation!=stream.sequence;
    if (page_request && page_request==m->h.correlation) {
        page_request=0;
        if (reading==GET_AUDIT && type==RESPONSE) {
            mall.audit=*b;
            print("Admin read record=%u",(unsigned)b->after);
            changed=true;
            return true;
        }
        if (type==DATA_PAGE)
            return received_page(b);
        if (type==ERROR_MSG) {
            if (!page && reading==GET_ENERGY && b->status==CONFLICT) {
                bucket=backfill=0;
                return true;
            }
            mall.ready=false;
            mall.notice="Core data unavailable";
            return false;
        }
        return false;
    }
    if (mall.pending && (type==RESULT || type==ERROR_MSG) &&
        b->status!=NO_AUTH && b->status!=EXPIRED) {
        mall.pending=false;
        registry_due=0;
        if (type==ERROR_MSG) print("MallShell command rejected code=%u",b->status);
        mall.notice=type==RESULT ? (b->op==EXPORT_FRAME ? "Saved on Core as frame.ppm":"Accepted by Core") :
            b->status==FORBIDDEN ? "Access denied" : b->status==UNAVAILABLE ?
            "Unavailable" : "State changed. Review and retry.";
        dirty=changed=true;
        return true;
    }
    if (type == ERROR_MSG) {
        if (b->status == NO_AUTH || b->status == EXPIRED) {
            reset_session();
            client.notice = "Session ended. Log in again.";
            return true;
        }
        if (client.role)
            return false;
        reset_session();
        client.notice = b->status == LOCKED ? "Account temporarily locked." :
                        b->status == LOGIN_FAILED ? "Incorrect username or password." :
                                                   "Login unavailable. Try again.";
        PRINT("Login rejected");
        return true;
    }
    if (type == RESULT && b->op == LOGIN && client.busy && !client.role &&
        b->value >= 1 && b->value <= 5 && b->after) {
        if (!cursor || strcmp(previous,client.name))
            cursor = b->after-1;
        memcpy(previous,client.name,sizeof(previous));
        memcpy(token,b->session,sizeof(token));
        client.role = b->value;
        client.shop = b->target;
        client.busy = false;
        client.notice = NULL;
        changed = true;
        print("MallShell authenticated role=%u",client.role);
        sync_from(SYNC_REQ);
        return true;
    }
    if (type == RESULT && b->op == LOGOUT && leaving) {
        reset_session();
        client.notice = "Signed out.";
        PRINT("MallShell logged out");
        return true;
    }
    if (leaving || !client.role)
        return type == SYNC_RESP || type == ACK;
    if (type == SYNC_RESP) {
        if (b->op == CAUGHT_UP) {
            cursor = b->after;
            sync_from(SUBSCRIBE);
        } else {
            event(b);
            sync_from(SYNC_REQ);
        }
        return true;
    }
    if (type == ACK && b->op == SUBSCRIBE) {
        client.live = changed = true;
        if (b->value==1) {
            mall.extended=b->status==1;
            mall.enabled=true;
            page=GET_PLAN;
        }
        PRINT("MallShell synchronized");
        return true;
    }
    return false;
}
static void advance(void) {
    struct tls *t = &stream.tls;
    long time = now();
    if (!enabled || time < retry)
        return;
    if (!t->fd) {
        last = time;
        t->fd = call(SOCK_OPEN,0,0);
        if (t->fd <= 0) {
            offline("Network unavailable. Retrying.");
            return;
        }
    }
    if (!client.secure && time-last > 3500) {
        offline("Core Server timeout. Retrying.");
        return;
    }
    if (!t->engine) {
        long rc = call3(SOCK_CONNECT,t->fd,1,8443);
        if (rc == AGAIN)
            return;
        if (rc || !tls_start(t,t->fd)) {
            offline("Core Server unavailable. Retrying.");
            return;
        }
    }
    if (!pump(&stream)) {
        if (!client.secure && t->verify.peer)
            PRINT("MallShell enrollment not accepted");
        offline(client.secure ? "Connection lost. Retrying." :
                t->verify.error ? "Server identity rejected." :
                t->verify.peer ? "Workstation revoked or not enrolled." : "Secure connection failed.");
        return;
    }
    if (t->ready && !hello) {
        hello = true;
        send_request(HELLO,(struct body){.target=node_id});
        return;
    }
    if (!hello)
        return;
    for (unsigned i=0; i<4 && t->fd; i++) {
        int rc = receive(&stream);
        if (!rc)
            break;
        bool ok = rc > 0 && process(&stream.decoder.m);
        crypto_wipe(&stream.decoder.m,sizeof(struct message));
        if (!ok) {
            offline("Protocol error. Reconnecting.");
            return;
        }
    }
    time=now();
    if (!client.secure) return;
    long age=time-last;
    if (age>6000) {
        offline("Server unavailable. Reconnecting.");
        return;
    }
    if (age>3500 && !reconnecting) {
        reconnecting=changed=true;
        client.status="Reconnecting";
        PRINT("MallShell reconnecting");
    }
    if (age>2000 && (!client.stale || resync)) {
        activity=checking=resync=false;
        client.stale = changed = true;
        client.status = reconnecting ? "Reconnecting":"Delayed";
        PRINT("MallShell stale");
    }
    if (!client.busy && !outstanding && time >= due) {
        sent_at=time;
        outstanding=stream.sequence+1;
        checking=client.stale;
        send_request(HEARTBEAT,(struct body){.op=activity ? USER_ACTIVE:0});
        activity=false;
        due = time+1000;
    }
}
unsigned client_wait(void) {
    if (client.busy || page_request || outstanding || stream.queued || !client.secure) return 2;
    return 4;
}
bool client_poll(void) {
    advance();
    fetch();
    for (unsigned k=0;k<TILES;k++) {
        struct preview_tile *tile=mall.tiles+k;
        if (tile->frame_id && (client.stale || now()-tile->received>=1000)) {
            tile->frame_id=0;
            changed=true;
        }
    }
    bool redraw = changed;
    changed = false;
    return redraw;
}
