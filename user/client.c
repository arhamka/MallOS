#include "client.h"
#include "wire.h"
#include <string.h>

struct connection client;
static struct wire stream;
static uint8_t token[32];
static char previous[32];
static uint64_t cursor, response;
static long last, due, retry, backoff = 250;
static bool enabled, hello, changed, leaving;

static void send_request(unsigned type,struct body b);
struct mall_cache mall;
struct place places[MAX_PLACES+1];
unsigned place_count;
static unsigned page,index_at,reading,slot,history_index;
static uint64_t page_request;
static long refresh,preview;
static bool dirty;
static void clear_mall(void) {
    crypto_wipe(&mall,sizeof(mall));
    crypto_wipe(places,sizeof(places));
    page=index_at=reading=slot=history_index=place_count=0;
    page_request=refresh=preview=0;
    dirty=false;
}
void watch_camera(unsigned slot,unsigned id) {
    struct preview_tile *tile=mall.tiles+slot;
    if (tile->desired==id)
        return;
    tile->desired=id;
    tile->frame_id=0;
    preview=0;
}
void change_device(unsigned id,unsigned version,unsigned op,unsigned value) {
    if (!mall.ready || mall.pending || leaving || client.stale)
        return;
    mall.pending=true;
    mall.notice="Awaiting Core";
    send_request(COMMAND,(struct body){.op=op,.target=id,.after=version,.value=value,.name="confirm"});
}
static void fetch(void) {
    if (!mall.enabled || !client.live || client.stale || leaving || page_request)
        return;
    long t=now();
    if (!page && (dirty || t>=refresh) && client.role!=5) {
        dirty=false;
        page=GET_DEVICES;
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
    if (!frame && !page)
        return;
    reading=frame ? WATCH:page;
    page_request=stream.sequence+1;
    send_request(QUERY,(struct body){.op=reading,.target=frame ? mall.tiles[slot].desired:index_at,.value=frame ? slot:0});
}
static bool received_page(struct body *b) {
    if (!mall.enabled || b->op!=reading)
        return false;
    if (b->op==WATCH) {
        if (b->target>MAX_PLACES || (b->value && b->value!=FRAME_BYTES))
            return false;
        if (b->status!=slot)
            return false;
        struct preview_tile *tile=mall.tiles+slot;
        tile->subscribed=b->target;
        preview=now()+(mall.tiles[1].desired ? 65:200);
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
    if (b->value>4 || b->target>MAX_PLACES || (b->target && b->target<=index_at))
        return false;
    mall.server_time=b->timestamp;
    for (unsigned j=0;j<b->value;j++) {
        if (page==GET_PLAN) {
            struct place p;
            memcpy(&p,b->data+j*sizeof(p),sizeof(p));
            if (!p.id || p.id>MAX_PLACES || p.id<=place_count || p.floor>=p.id || p.zone>=p.id ||
                p.kind<MALL || p.kind>DOOR || p.name[23] || p.category>5 ||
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
    if (page==GET_PLAN && client.role!=5)
        page=GET_DEVICES;
    else if (page==GET_DEVICES) {
        page=GET_HISTORY;
        history_index=0;
    } else {
        mall.history_count=history_index;
        if (!mall.ready)
            print("MallShell plan synced through=%u",place_count);
        changed |= !mall.ready;
        mall.ready=true;
        page=0;
        refresh=now()+500;
    }
    return true;
}
static void reset_session(void) {
    clear_mall();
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
    response = 0;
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
    dirty=true;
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
    if (client.stale) {
        client.stale = false;
        client.status = "Core online";
        changed = true;
    }
    if (!client.secure) {
        if (type != ACK || b->target != client.node) {
            offline(b->status == CONFLICT ? "Workstation already connected." :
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
        changed |= client.role != 0;
        return true;
    }
    if (leaving && (type==DATA_PAGE || (type==RESULT && b->op!=LOGOUT) || type==ERROR_MSG))
        return type!=ERROR_MSG || m->h.correlation!=stream.sequence;
    if (page_request && page_request==m->h.correlation) {
        page_request=0;
        if (type==DATA_PAGE)
            return received_page(b);
        if (type==ERROR_MSG) {
            mall.ready=false;
            mall.notice="Core data unavailable";
            return false;
        }
        return false;
    }
    if (mall.pending && (type==RESULT || type==ERROR_MSG) &&
        b->status!=NO_AUTH && b->status!=EXPIRED) {
        mall.pending=false;
        mall.notice=type==RESULT ? "Accepted by Core" :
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
    if (time-last > 3500) {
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
                t->verify.peer ? "Check workstation enrollment." : "Secure connection failed.");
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
    if (client.secure && !client.stale && time-last > 2000) {
        client.stale = changed = true;
        client.status = "Core stale";
        PRINT("MallShell stale");
    }
    if (client.secure && !client.busy && time >= due) {
        send_request(HEARTBEAT,(struct body){0});
        due = time+1000;
    }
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
