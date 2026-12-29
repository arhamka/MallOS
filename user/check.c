#include <string.h>
#include "wire.h"
#include "db.h"
static struct wire w;
static uint64_t request;
static struct body exchange(unsigned type, struct body b, unsigned expect) {
    CHECK(enqueue(&w, type, ++request, b));
    long deadline = now()+6000;
    while (now() < deadline) {
        CHECK(pump(&w));
        int n = receive(&w);
        CHECK(n >= 0);
        if (n) {
            struct message *m = &w.decoder.m;
            CHECK(m->h.correlation == request && m->h.type == expect);
            return m->b;
        }
        delay(1);
    }
    stop(1);
}
struct fixture {
    char name[32], password[64];
    unsigned role, mode;
};
static void role_test(unsigned role,struct body q) {
    // Independent expectations in module order, encoded as view and change bits.
    static const char *view[] = {"111111101111","111111101110","111001101100",
                                 "101111101100","100100110100"};
    static const char *edit[] = {"001011101011","000001101000","001001001000",
                                 "000010000000","000000110000"};
    for (unsigned i=0; i<12; i++) {
        bool see = view[role-1][i]=='1', change = edit[role-1][i]=='1';
        q.op = GET_PERMISSION;
        q.value = i;
        q.target = role == 5;
        struct body r = exchange(QUERY,q,see ? RESPONSE : ERROR_MSG);
        CHECK(see ? (r.value & 1) && !!(r.value & 2)==change : r.status == FORBIDDEN);
        q.op = EDIT_MODULE;
        CHECK(exchange(COMMAND,q,ERROR_MSG).status == (change ? UNSUPPORTED : FORBIDDEN));
    }
    if (role == 5) {
        q.op = GET_PERMISSION;
        q.value = 7;
        q.target = 2;
        CHECK(exchange(QUERY,q,ERROR_MSG).status == FORBIDDEN);
    }
    if (role != 1) {
        q.op = SET_ACCOUNT;
        q.target = 1;
        q.value = 1;
        CHECK(exchange(COMMAND,q,ERROR_MSG).status == FORBIDDEN);
    }
    print("role matrix verified role=%u",role);
}
static void event_test(struct body q, struct body b, struct body session, unsigned mode) {
    q.after = session.after-1;
    q.value = 1;
    if (mode == 13) {
        CHECK(exchange(SUBSCRIBE,q,ERROR_MSG).status == FORBIDDEN);
        CHECK(exchange(SYNC_REQ,q,ERROR_MSG).status == FORBIDDEN);
        q.value = 0;
    }
    struct body ev = exchange(SYNC_REQ,q,SYNC_RESP);
    CHECK(ev.op == SIGNED_IN && ev.after == session.after && ev.target == node_id);
    CHECK(exchange(SYNC_REQ,q,SYNC_RESP).after == ev.after);
    CHECK(exchange(SUBSCRIBE,q,ACK).after >= ev.after);
    uint64_t last = 0;
    long deadline = now()+10000;
    while (now() < deadline) {
        CHECK(pump(&w));
        int rc = receive(&w);
        CHECK(rc >= 0);
        if (!rc) {
            delay(1);
            continue;
        }
        struct message *m = &w.decoder.m;
        CHECK(m->h.type == EVENT && m->b.after > last);
        last = m->b.after;
        if (mode == 13 || (m->b.target != node_id && m->b.op == SIGNED_IN))
            break;
        if (last == session.after)
            PRINT("waiting for remote event");
    }
    CHECK(last >= session.after && now() < deadline);
    PRINT("subscription verified");
    if (mode == 12) {
        drop(&w);
        delay(800);
        request = 0;
        CHECK(tls_start(&w.tls,connect_core(3000)));
        CHECK(exchange(HELLO,(struct body){.target=node_id},ACK).target == node_id);
        CHECK(exchange(SYNC_REQ,q,ERROR_MSG).status == NO_AUTH);
        session = exchange(AUTH,b,RESULT);
        memcpy(q.session,session.session,32);
        q.after = last;
        unsigned recovered = 0;
        for (unsigned j=0; j<32; ++j) {
            ev = exchange(SYNC_REQ,q,SYNC_RESP);
            if (ev.op == CAUGHT_UP)
                break;
            CHECK(ev.after > q.after);
            q.after = ev.after;
            if (ev.op == OFFLINE_EVENT)
                recovered++;
        }
        CHECK(recovered && ev.op == CAUGHT_UP);
        PRINT("authorized replay verified");
    }
}
static struct state read_device(struct body q,unsigned id) {
    q.op=GET_DEVICES;
    q.target=id-1;
    q.value=0;
    struct body b=exchange(QUERY,q,DATA_PAGE);
    struct state s;
    memcpy(&s,b.data,sizeof(s));
    CHECK(b.value && s.device==id);
    return s;
}
static struct body mutation(struct body q,struct state s,unsigned op) {
    q.op=op;
    q.target=s.device;
    q.after=s.version;
    q.value=op==SET_LOCK;
    memcpy(q.name,"confirm",8);
    return q;
}
static void operations_test(unsigned role,struct body q) {
    q.value=0;
    q.op=GET_PLAN;
    q.target=0;
    unsigned seen=0;
    do {
        struct body b=exchange(QUERY,q,DATA_PAGE);
        for (unsigned i=0;i<b.value;i++) {
            struct place p;
            memcpy(&p,b.data+i*sizeof(p),sizeof(p));
            CHECK(role!=TENANT || p.kind< CAMERA);
            CHECK(role!=FACILITIES || p.kind!=CAMERA);
            seen++;
        }
        q.target=b.target;
    } while (q.target);
    CHECK(seen==(role==TENANT ? 63:role==FACILITIES ? 91:115));
    q.op=WATCH;
    q.target=10;
    if (role==TENANT || role==FACILITIES)
        CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
    else {
        struct body b=exchange(QUERY,q,DATA_PAGE);
        CHECK(b.value==FRAME_BYTES && b.data[0]);
    }
    struct body save=q;
    save.op=EXPORT_FRAME;
    if (role==ADMIN || role==SECURITY) {
        save.after=read_device(q,10).version;
        CHECK(exchange(COMMAND,save,ERROR_MSG).status==BAD_FRAME);
        memcpy(save.name,"confirm",8);
        CHECK(exchange(COMMAND,save,RESULT).op==EXPORT_FRAME);
        save.target=11;
        CHECK(exchange(COMMAND,save,ERROR_MSG).status==FORBIDDEN);
    } else {
        memcpy(save.name,"confirm",8);
        CHECK(exchange(COMMAND,save,ERROR_MSG).status==FORBIDDEN);
    }
    if (role==ADMIN) {
        struct state s=read_device(q,12);
        struct body change=mutation(q,s,SET_DEVICE);
        change.value=1;
        CHECK(exchange(COMMAND,change,RESULT).op==SET_DEVICE);
        s=read_device(q,12);
        CHECK(s.suspended && s.health==UNKNOWN_LINK);
        q.target=12;
        CHECK(!exchange(QUERY,q,DATA_PAGE).value);
        CHECK(exchange(COMMAND,mutation(q,s,SET_DEVICE),RESULT).op==SET_DEVICE);
        PRINT("Registry policy verified");
        return;
    }
    CHECK(exchange(COMMAND,mutation(q,(struct state){.device=12},SET_DEVICE),ERROR_MSG).status==FORBIDDEN);
    if (role!=SECURITY) {
        struct state s={.device=11};
        CHECK(exchange(COMMAND,mutation(q,s,SET_LOCK),ERROR_MSG).status==FORBIDDEN);
        if (role!=MANAGER)
            CHECK(exchange(COMMAND,mutation(q,s,ACK_FAULT),ERROR_MSG).status==FORBIDDEN);
        if (role==TENANT) {
            q.op=GET_DEVICES;
            CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
            q.op=GET_HISTORY;
            CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
        }
        PRINT("Scoped access verified");
        return;
    }
    struct state s=read_device(q,11);
    struct body b=mutation(q,s,SET_LOCK);
    memset(b.name,0,32);
    CHECK(exchange(COMMAND,b,ERROR_MSG).status==BAD_FRAME);
    b=mutation(q,s,SET_LOCK);
    b.target=999;
    CHECK(exchange(COMMAND,b,ERROR_MSG).status==BAD_FRAME);
    CHECK(exchange(COMMAND,mutation(q,read_device(q,13),SET_LOCK),ERROR_MSG).status==FORBIDDEN);
    CHECK(exchange(COMMAND,mutation(q,read_device(q,19),SET_LOCK),ERROR_MSG).status==UNAVAILABLE);
    s=read_device(q,19);
    CHECK(s.stage==RAISED);
    b=mutation(q,s,ACK_FAULT);
    CHECK(exchange(COMMAND,b,RESULT).op==ACK_FAULT);
    CHECK(exchange(COMMAND,b,ERROR_MSG).status==CONFLICT);
    s=read_device(q,19);
    CHECK(s.stage==ASSIGNED && exchange(COMMAND,mutation(q,s,CLOSE_FAULT),ERROR_MSG).status==BAD_STATE);
    for (unsigned id=11;id<=17;id+=2) {
        if (id==13)
            continue;
        b=mutation(q,read_device(q,id),SET_LOCK);
        CHECK(exchange(COMMAND,b,RESULT).op==SET_LOCK);
        CHECK(exchange(COMMAND,b,ERROR_MSG).status==REPEATED);
        long end=now()+2500;
        do {
            delay(40);
            s=read_device(q,id);
        } while (now()<end && s.outcome==PENDING);
        CHECK(s.outcome==(id==11 ? CONFIRMED:id==15 ? REJECTED:UNCERTAIN));
        CHECK(s.bits==(id==11 ? LOCKED_BIT:0));
    }
    PRINT("Command safety, outcomes and incident workflow verified");
}
static struct state command_check(struct body q,unsigned id,unsigned op,unsigned value,unsigned expected) {
    struct state s=read_device(q,id);
    struct body command=mutation(q,s,op);
    command.value=value;
    CHECK(exchange(COMMAND,command,RESULT).op==op);
    struct body duplicate=exchange(COMMAND,command,ERROR_MSG);
    CHECK(duplicate.status==REPEATED);
    // Like MallShell, maintain liveness while an unresponsive device
    // consumes its own deadline. This keepalive carries no user activity.
    long limit=now()+3000,beat=now();
    do {
        if (now()>=beat) {
            CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp>0);
            beat=now()+750;
        }
        delay(35);
        s=read_device(q,id);
    } while (s.outcome==PENDING && now()<limit);
    CHECK(s.outcome==expected && s.command==value);
    return s;
}
static struct schedule first_timer(struct body q, unsigned *utc) {
    q.op=GET_TIMERS;
    q.target=q.value=0;
    struct body b=exchange(QUERY,q,DATA_PAGE);
    CHECK(b.value==4 && b.target==4);
    struct schedule t;
    memcpy(&t,b.data,sizeof(t));
    CHECK(t.device==117);
    *utc=b.timestamp;
    return t;
}
static void control_test(unsigned role,struct body q,bool reboot) {
    q.value=0;
    unsigned utc;
    if (reboot) {
        struct schedule t=first_timer(q,&utc);
        CHECK(t.enabled && t.level==63 && t.result==CONFIRMED && t.last%86400==t.end && t.next>utc);
        PRINT("Schedule replay verified");
        return;
    }
    if (role!=FACILITIES) {
        struct body bad=mutation(q,(struct state){.device=117},SET_LIGHT);
        CHECK(exchange(COMMAND,bad,ERROR_MSG).status==FORBIDDEN);
        bad.op=SET_TIMER;
        CHECK(exchange(COMMAND,bad,ERROR_MSG).status==FORBIDDEN);
    }
    if (role==FACILITIES || role==TENANT) {
        struct body bad=mutation(q,(struct state){.device=118},ANNOUNCE);
        bad.value=1;
        CHECK(exchange(COMMAND,bad,ERROR_MSG).status==FORBIDDEN);
    }
    if (role==FACILITIES) {
        struct body cmd=mutation(q,read_device(q,117),SET_LIGHT);
        cmd.value=101;
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==BAD_FRAME);
        cmd.value=50;
        memset(cmd.name,0,sizeof(cmd.name));
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==BAD_FRAME);
        cmd=mutation(q,read_device(q,120),SET_LIGHT);
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==FORBIDDEN);
        cmd=mutation(q,read_device(q,129),SET_LIGHT);
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==UNAVAILABLE);
        CHECK(command_check(q,117,SET_LIGHT,100,CONFIRMED).bits==100);
        CHECK(command_check(q,117,SET_LIGHT,42,CONFIRMED).bits==42);
        CHECK(command_check(q,117,SET_LIGHT,0,CONFIRMED).bits==0);
        command_check(q,123,SET_LIGHT,67,REJECTED);
        command_check(q,126,SET_LIGHT,70,UNCERTAIN);
        struct schedule t=first_timer(q,&utc);
        CHECK(t.manual);
        struct body timer=mutation(q,(struct state){.device=117,.version=t.version},SET_TIMER);
        timer.value=0xff00|63;
        timer.status=timer.timestamp=123;
        CHECK(exchange(COMMAND,timer,ERROR_MSG).status==BAD_FRAME);
        timer.status=(utc+4)%86400;
        timer.timestamp=(utc+10)%86400;
        CHECK(exchange(COMMAND,timer,RESULT).op==SET_TIMER);
        CHECK(exchange(COMMAND,timer,ERROR_MSG).status==CONFLICT);
        t=first_timer(q,&utc);
        CHECK(!t.manual && t.enabled && t.next%86400==t.start);
        long deadline=now()+8500, heartbeat=0;
        bool saw_on=false;
        do {
            if (now()>=heartbeat) {
                CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp>0);
                heartbeat=now()+750;
            }
            delay(100);
            struct state s=read_device(q,117);
            saw_on|=s.automatic && s.outcome==CONFIRMED && s.bits==63;
            if (saw_on && s.automatic && s.outcome==CONFIRMED && !s.bits) break;
        } while (now()<deadline);
        CHECK(saw_on && now()<deadline);
        t=first_timer(q,&utc);
        CHECK(t.last%86400==t.end && t.result==CONFIRMED && t.next>utc);
        PRINT("Lighting and schedule verified");
    } else if (role==SECURITY) {
        struct body cmd=mutation(q,read_device(q,118),ANNOUNCE);
        cmd.value=6;
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==BAD_FRAME);
        cmd.target=121;
        cmd.value=1;
        CHECK(exchange(COMMAND,cmd,ERROR_MSG).status==FORBIDDEN);
        CHECK(command_check(q,118,ANNOUNCE,3,CONFIRMED).bits==3);
        command_check(q,124,ANNOUNCE,2,REJECTED);
        command_check(q,127,ANNOUNCE,1,UNCERTAIN);
        delay(1400);
        CHECK(!read_device(q,118).bits);
        PRINT("Announcement verified");
    } else if (role==MANAGER) {
        CHECK(command_check(q,130,ANNOUNCE,5,CONFIRMED).bits==5);
        PRINT("Manager announcement verified");
    } else {
        CHECK(role==TENANT);
        q.op=GET_TIMERS;
        CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
        PRINT("Tenant controls denied");
    }
}
static void directory_test(struct body q,unsigned role,bool replay) {
    struct listing first={0},second={0};
    q.op=GET_SHOPS;
    q.target=q.value=0;
    unsigned seen=0;
    do {
        struct body b=exchange(QUERY,q,DATA_PAGE);
        CHECK(b.value<=3);
        for (unsigned i=0;i<b.value;i++) {
            struct listing l;
            memcpy(&l,b.data+i*sizeof(l),sizeof(l));
            CHECK(l.version && l.contact[0] && l.from<l.until);
            if (!seen) first=l;
            if (seen==1) second=l;
            CHECK(l.tenant==(!seen && (role==ADMIN || role==MANAGER || role==TENANT) ? 5u:0u));
            seen++;
        }
        q.target=b.target;
    } while(q.target);
    CHECK(seen==30 && first.id && second.id!=first.id);
    if (replay) {
        CHECK(!strcmp(first.contact,"New shop desk") && first.open);
        CHECK(!strcmp(second.contact,"Management desk") && !second.open && second.from==480);
        PRINT("Verified listing replay");
        return;
    }
    struct listing l=role==TENANT ? first:second;
    struct body edit={.op=EDIT_SHOP,.target=l.id,.after=l.version,.value=l.open,
        .status=l.from,.timestamp=l.until,.name="confirm",.secret="New shop desk"};
    memcpy(edit.session,q.session,32);
    if (role==TENANT) {
        edit.target=second.id;
        CHECK(exchange(COMMAND,edit,ERROR_MSG).status==FORBIDDEN);
        edit.target=first.id;
        edit.value=0;
        CHECK(exchange(COMMAND,edit,ERROR_MSG).status==FORBIDDEN);
        edit.value=1;
    } else if (role==MANAGER) {
        edit.value=0;
        edit.status=1500;
        CHECK(exchange(COMMAND,edit,ERROR_MSG).status==BAD_FRAME);
        edit.status=480;
        memcpy(edit.secret,"Management desk",16);
    } else if (role!=ADMIN) {
        CHECK(exchange(COMMAND,edit,ERROR_MSG).status==FORBIDDEN);
    }
    if (role==TENANT || role==MANAGER) {
        CHECK(exchange(COMMAND,edit,RESULT).op==EDIT_SHOP);
        CHECK(exchange(COMMAND,edit,ERROR_MSG).status==CONFLICT);
    }
    PRINT("Verified scoped directory");
}
static struct product item(struct body q,unsigned unit,unsigned index) {
    q.op=GET_PRODUCTS;
    q.target=unit;
    q.value=index;
    struct body b=exchange(QUERY,q,DATA_PAGE);
    struct product p;
    memcpy(&p,b.data,sizeof(p));
    CHECK(b.status==unit && b.value && p.shop==unit && p.id==(unit-1)*PRODUCT_LIMIT+index+1);
    return p;
}
static unsigned private_events(struct body q,unsigned unit,unsigned after,bool global) {
    q.op=0;
    q.value=global;
    q.after=after;
    unsigned count=0;
    for (unsigned i=0;i<=HISTORY;i++) {
        struct body b=exchange(SYNC_REQ,q,SYNC_RESP);
        if (b.op==CAUGHT_UP) return count;
        CHECK(b.op!=SNAPSHOT && b.after>q.after);
        q.after=b.after;
        if (b.op>=PRODUCT_ADD && b.op<=PRODUCT_ARCHIVE) {
            CHECK(!global && (b.target-1)/PRODUCT_LIMIT+1==unit);
            count++;
        }
    }
    stop(1);
}
static void inventory_test(struct body q,unsigned mode,unsigned unit) {
    q.value=0;
    if (mode==29 || mode==30) {
        q.target=1;
        q.op=GET_PRODUCTS;
        CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
        q.op=GET_MOVES;
        CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
        for (unsigned op=CREATE_PRODUCT;op<=ARCHIVE_PRODUCT;op++) {
            q.op=op;
            CHECK(exchange(COMMAND,q,ERROR_MSG).status==FORBIDDEN);
        }
        if (mode==30) {
            CHECK(!private_events(q,0,120,true));
            // Locate a private audit slot without inspecting its contents.
            q.op=GET_AUDIT;
            for (q.after=180;q.after<200;q.after++) {
                struct body row=exchange(QUERY,q,RESPONSE);
                if (strcmp(row.detail,"Private activity")) continue;
                CHECK(!row.op && !row.target && !row.value && !row.status && !row.name[0] &&
                      !row.secret[0] && row.after==q.after && row.timestamp);
                break;
            }
            CHECK(q.after<200);
            PRINT("Admin privacy verified");
            return;
        }
        CHECK(unit==2 && item(q,2,0).stock==20);
        q.value=1;
        CHECK(exchange(SUBSCRIBE,q,ERROR_MSG).status==FORBIDDEN);
        q.value=0;
        q.op=CREATE_PRODUCT;
        q.target=unit;
        q.status=2;
        q.timestamp=101;
        memcpy(q.name,"NEW-1",6);
        memcpy(q.secret,"Private",8);
        CHECK(exchange(COMMAND,q,RESULT).target==68);
        CHECK(private_events(q,2,120,false)==4);
        PRINT("Tenant isolation verified");
        return;
    }
    CHECK(unit==1);
    struct product first=item(q,1,0);
    if (mode==31) {
        CHECK(first.stock==21 && item(q,1,3).status==RETIRED);
        q.op=GET_MOVES;
        q.target=1;
        struct body b=exchange(QUERY,q,DATA_PAGE);
        struct movement m;
        memcpy(&m,b.data,sizeof(m));
        CHECK(m.id==4 && m.before==8 && !m.after && m.status==EMPTY);
        CHECK(private_events(q,1,120,false)==10);
        struct body fill={.op=CREATE_PRODUCT,.target=1,.value=MAX_STOCK,.status=5,
            .timestamp=((uint64_t)MAX_STOCK<<32)|MAX_PRICE,.name="SKU-",.secret="Capacity test"};
        memcpy(fill.session,q.session,32);
        for (unsigned i=5;i<=PRODUCT_LIMIT;i++) {
            decimal(fill.name+4,i);
            CHECK(exchange(COMMAND,fill,RESULT).target==i);
            if (!(i%10)) CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp);
        }
        decimal(fill.name+4,PRODUCT_LIMIT+1);
        CHECK(exchange(COMMAND,fill,ERROR_MSG).status==UNAVAILABLE);
        CHECK(item(q,1,PRODUCT_LIMIT-1).stock==MAX_STOCK && item(q,1,0).stock==21);
        q.value=MOVEMENTS;
        CHECK(!exchange(QUERY,q,DATA_PAGE).value);
        PRINT("Inventory full and movement ring verified");
        PRINT("Stock replay verified");
        return;
    }
    struct body adjust={.op=ADD_STOCK,.name="confirm",.target=1,.value=1};
    memcpy(adjust.session,q.session,32);
    // Both writers submit the original seed version even if one connects late.
    struct body scan=q;
    scan.op=GET_MOVES;
    scan.target=1;
    do {
        struct body page=exchange(QUERY,scan,DATA_PAGE);
        for (unsigned i=0;i<page.value;i++) {
            struct movement m;
            memcpy(&m,page.data+i*sizeof(m),sizeof(m));
            if (m.id==1 && m.action==PRODUCT_ADD) adjust.after=m.version;
        }
        scan.value=page.target;
    } while (scan.value);
    CHECK(adjust.after);
    bool stale=first.version!=adjust.after;
    if (!stale) {
        CHECK(enqueue(&w,COMMAND,++request,adjust));
        long until=now()+3000;
        for (;;) {
            CHECK(now()<until && pump(&w));
            int n=receive(&w);
            CHECK(n>=0);
            if (n) break;
            delay(1);
        }
        struct message *m=&w.decoder.m;
        CHECK(m->h.correlation==request);
        stale=m->h.type==ERROR_MSG && m->b.status==CONFLICT;
        CHECK(stale || (m->h.type==RESULT && m->b.target==1));
    } else CHECK(exchange(COMMAND,adjust,ERROR_MSG).status==CONFLICT);
    if (stale) PRINT("Stock race conflict");
    else PRINT("Stock race won");
    CHECK(item(q,1,0).stock==21);
    if (mode==28) return;
    struct body add={.op=CREATE_PRODUCT,.target=unit,.value=10,.status=3,
        .timestamp=(4ULL<<32)|2599,.name="NEW-1",.secret="Market bag"};
    memcpy(add.session,q.session,32);
    struct body bad=add;
    bad.name[0]='!';
    CHECK(exchange(COMMAND,bad,ERROR_MSG).status==BAD_FRAME);
    bad=add;
    bad.timestamp=0;
    CHECK(exchange(COMMAND,bad,ERROR_MSG).status==BAD_FRAME);
    bad=add;
    bad.value=UINT32_MAX;
    CHECK(exchange(COMMAND,bad,ERROR_MSG).status==BAD_FRAME);
    CHECK(exchange(COMMAND,add,RESULT).target==4);
    CHECK(exchange(COMMAND,add,ERROR_MSG).status==CONFLICT);
    struct product p=item(q,unit,3);
    CHECK(p.price==2599 && p.stock==10 && p.threshold==4 && p.status==AVAILABLE);
    add.op=EDIT_PRODUCT;
    add.target=4;
    add.after=p.version;
    add.value=0;
    add.timestamp=(5ULL<<32)|2399;
    CHECK(exchange(COMMAND,add,RESULT).target==4);
    p=item(q,unit,3);
    CHECK(p.price==2399 && p.threshold==5);
    adjust.target=4;
    adjust.after=p.version;
    adjust.value=UINT32_MAX;
    CHECK(exchange(COMMAND,adjust,ERROR_MSG).status==BAD_FRAME);
    adjust.op=REMOVE_STOCK;
    CHECK(exchange(COMMAND,adjust,ERROR_MSG).status==BAD_FRAME);
    adjust.value=5;
    CHECK(exchange(COMMAND,adjust,RESULT).target==4);
    CHECK(exchange(COMMAND,adjust,ERROR_MSG).status==CONFLICT);
    p=item(q,unit,3);
    CHECK(p.status==LOW && p.stock==5);
    struct body ev=q;
    ev.after=p.version-1;
    CHECK(exchange(SYNC_REQ,ev,SYNC_RESP).value==ALERT_LOW);
    adjust.after=p.version;
    adjust.op=ADD_STOCK;
    adjust.value=3;
    CHECK(exchange(COMMAND,adjust,RESULT).target==4);
    p=item(q,unit,3);
    CHECK(p.status==AVAILABLE && p.stock==8);
    ev.after=p.version-1;
    CHECK(exchange(SYNC_REQ,ev,SYNC_RESP).value==ALERT_CLEARED);
    adjust.after=p.version;
    adjust.op=ARCHIVE_PRODUCT;
    adjust.value=0;
    CHECK(exchange(COMMAND,adjust,ERROR_MSG).status==BAD_STATE);
    adjust.op=REMOVE_STOCK;
    adjust.value=8;
    CHECK(exchange(COMMAND,adjust,RESULT).target==4);
    p=item(q,unit,3);
    CHECK(p.status==EMPTY);
    adjust.after=p.version;
    adjust.op=ARCHIVE_PRODUCT;
    adjust.value=0;
    CHECK(exchange(COMMAND,adjust,RESULT).target==4);
    CHECK(item(q,unit,3).status==RETIRED);
    PRINT("Stock changes verified");
}
static void activity_test(struct body q,unsigned role) {
    q.op=GET_MEMBERS;
    q.value=0;
    if (role!=ADMIN) CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
    else {
        unsigned count=0;
        do {
            struct body b=exchange(QUERY,q,DATA_PAGE);
            CHECK(b.value<=3);
            count+=b.value;
            q.target=b.target;
        } while (q.target);
        CHECK(count==11);
    }
    q.op=GET_ACTIVITY;
    if (role==TENANT) {
        CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
        PRINT("Private reports only");
        return;
    }
    unsigned last=UINT32_MAX,presence=0,cctv=0,pa=0,lights=0,alarms=0,energy=0,pages=0;
    do {
        struct body b=exchange(QUERY,q,DATA_PAGE);
        CHECK(b.value<=6 && !b.status && ++pages<=ACTIVITY_LIMIT/6+1);
        for (unsigned i=0;i<b.value;i++) {
            struct activity a;
            memcpy(&a,b.data+i*sizeof(a),sizeof(a));
            CHECK(a.seq<last && a.time>=1704067200);
            last=a.seq;
            if (!a.device) {
                CHECK(a.action==ONLINE_EVENT || a.action==OFFLINE_EVENT);
                presence++;
            } else {
                CHECK(a.device<=139 && a.action>=STATE_CHANGE && a.action<=DEVICE_POLICY && a.action!=VIEWED);
                if (a.device<=115) cctv++;
                else if (a.device%3==1) pa++;
                else if (a.device%3==0) lights++;
                else energy++;
                alarms+=a.action==INCIDENT_OPEN;
            }
        }
        q.target=b.target;
        CHECK(!q.target || q.target==last);
    } while (q.target);
    CHECK(!!presence==(role==ADMIN || role==MANAGER));
    CHECK(!!cctv==(role!=FACILITIES) && !!lights==(role!=SECURITY) && !!energy==(role!=SECURITY));
    CHECK(pa>=8 && alarms && pages>1);
    q.target=UINT32_MAX;
    CHECK(exchange(QUERY,q,ERROR_MSG).status==BAD_FRAME);
    PRINT("Scoped report pages verified");
}
static void login_test(struct fixture *f) {
    struct body b = {.op=LOGIN};
    memcpy(b.name,f->name,sizeof(b.name));
    memcpy(b.secret,f->password,sizeof(b.secret));
    if (f->mode == 1) {
        b.secret[0] = '!';
        for (unsigned i=0; i<3; i++)
            CHECK(exchange(AUTH,b,ERROR_MSG).status == (i<2 ? LOGIN_FAILED : LOCKED));
        memcpy(b.secret,f->password,sizeof(b.secret));
        CHECK(exchange(AUTH,b,ERROR_MSG).status == LOCKED);
        PRINT("lockout verified");
    } else if (f->mode == 2) {
        CHECK(exchange(AUTH,b,ERROR_MSG).status == LOGIN_FAILED);
        PRINT("disabled account rejected");
    } else {
        struct body session = exchange(AUTH,b,RESULT);
        CHECK(session.value == f->role);
        struct body q = {.op=GET_STATUS,.value=1};
        if (f->mode != 19)
            CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
        memcpy(q.session,session.session,32);
        CHECK(exchange(QUERY,q,RESPONSE).value == f->role);
        if (f->mode==32) {
            activity_test(q,f->role);
            return;
        }
        if (f->mode>=27 && f->mode<=31) {
            inventory_test(q,f->mode,session.target);
            return;
        }
        if (f->mode==25 || f->mode==26) {
            directory_test(q,f->role,f->mode==26);
            return;
        }
        if (f->mode==23 || f->mode==24) {
            control_test(f->role,q,f->mode==24);
            return;
        }
        if (f->mode==22) {
            q.op=GET_ENERGY;
            q.value=0;
            if (f->role==SECURITY || f->role==TENANT) {
                CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
                q.target=1;
                CHECK(exchange(QUERY,q,ERROR_MSG).status==FORBIDDEN);
                PRINT("Energy denied");
            } else {
                struct body page=exchange(QUERY,q,DATA_PAGE);
                CHECK(page.value==AREAS && page.target && page.status==255);
                q.target=page.target;
                page=exchange(QUERY,q,DATA_PAGE);
                struct reading r[AREAS];
                memcpy(r,page.data,sizeof(r));
                CHECK(page.status==255 && r[0].watts==4000 && r[0].delta &&
                      r[0].delta%1000000==0 && r[0].total>=r[0].delta);
                CHECK(page.target);
                q.target=page.target;
                page=exchange(QUERY,q,DATA_PAGE);
                struct reading prior[AREAS];
                memcpy(prior,page.data,sizeof(prior));
                for (unsigned i=0;i<AREAS;i++) {
                    // A flush can split a batch between any two reports.
                    // Check every meter against its own earlier counter.
                    unsigned step=(4000+i*420)*250;
                    unsigned count=r[i].delta/step;
                    print("Energy meter=%u intervals=%u delta=%u",i,count,(unsigned)r[i].delta);
                    CHECK(r[i].watts==4000+i*420 && r[i].delta==count*step && count &&
                          r[i].total==prior[i].total+r[i].delta && r[i].total%step==0);
                    CHECK(count+1>=r[0].delta/1000000 && count<=r[0].delta/1000000+1);
                }
                q.target=0xffffffff;
                CHECK(exchange(QUERY,q,ERROR_MSG).status==CONFLICT);
                PRINT("Energy integrals verified");
            }
            return;
        }
        if (f->mode==21) {
            operations_test(f->role,q);
            return;
        }
        if (f->mode == 15) {
            q.op = GET_AUDIT;
            q.after = session.after;
            if (f->role == ADMIN) {
                struct body row = exchange(QUERY,q,RESPONSE);
                CHECK(row.after == q.after && row.op == SIGNED_IN && row.target == node_id &&
                      row.timestamp <= session.timestamp && row.timestamp > 0 && row.value == 1 && !row.status &&
                      !strcmp(row.name,"1/1") && !row.secret[0] &&
                      !crypto_verify32(row.session,(uint8_t[32]){0}));
                q.after = 0;
                CHECK(exchange(QUERY,q,ERROR_MSG).status == CONFLICT);
                PRINT("audit query verified");
            } else {
                CHECK(exchange(QUERY,q,ERROR_MSG).status == FORBIDDEN);
                PRINT("audit denial verified");
            }
        }
        if (f->mode == 16) {
            q.op = GET_PERMISSION;
            q.value = 11;
            for (unsigned j=0; j<130; j++) {
                struct body r = exchange(QUERY,q,ERROR_MSG);
                if (r.status == UNAVAILABLE) {
                    CHECK(j > 90 && exchange(COMMAND,(struct body){0},ERROR_MSG).status == UNAVAILABLE);
                    PRINT("audit full verified");
                    return;
                }
                CHECK(r.status == FORBIDDEN);
                if (!(j%10))
                    CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp > 0);
            }
            stop(1);
        }
        if (f->mode == 14) {
            q.op = GET_PERMISSION;
            q.value = 11;
            for (int i=0; i<260; i++) {
                CHECK(exchange(QUERY,q,ERROR_MSG).status == FORBIDDEN);
                if (i%20 == 0)
                    CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp > 0);
            }
            q.value = 0;
            q.after = session.after;
            struct body snapshot = exchange(SYNC_REQ,q,SYNC_RESP);
            CHECK(snapshot.op == SNAPSHOT && snapshot.after > q.after+256 &&
                  snapshot.target == node_id && snapshot.value == f->role);
            q.after = snapshot.after;
            CHECK(exchange(SYNC_REQ,q,SYNC_RESP).op == CAUGHT_UP);
            PRINT("history fallback verified");
        }
        if (f->mode == 12 || f->mode == 13) {
            event_test(q,b,session,f->mode);
            return;
        }
        if (f->mode == 10) {
            PRINT("presence interruption ready");
            delay(7500);
            drop(&w);
            request = 0;
            CHECK(tls_start(&w.tls,connect_core(3000)));
            CHECK(exchange(HELLO,(struct body){.target=node_id},ACK).target == node_id);
            CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
            struct body fresh = exchange(AUTH,b,RESULT);
            CHECK(crypto_verify32(fresh.session,q.session));
            memcpy(q.session,fresh.session,32);
            CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp > 0);
            PRINT("presence reauthenticated");
        }
        if (f->mode == 11) {
            for (int j=0; j<12; j++) {
                CHECK(exchange(HEARTBEAT,q,HEARTBEAT).timestamp > 0);
                delay(900);
            }
            PRINT("uninterrupted peer verified");
        }
        if (f->mode == 8 || f->mode == 17 || f->mode == 18) {
            if (f->mode == 17)
                PRINT("waiting for account change");
            if (f->mode == 18) {
                // Renew idle time for eight seconds. Absolute lifetime is ten.
                for (int j=0; j<8; ++j) {
                    delay(500);
                    CHECK(exchange(QUERY,q,RESPONSE).value == f->role);
                }
            }
            long deadline = now()+(f->mode == 17 ? 6000 : 4000);
            while (now() < deadline) {
                CHECK(pump(&w));
                int rc = receive(&w);
                CHECK(rc >= 0);
                if (rc)
                    break;
                delay(1);
            }
            CHECK(w.decoder.m.h.type == EVENT && w.decoder.m.b.op == SESSION_END &&
                  w.decoder.m.b.status == (unsigned)(f->mode == 17 ? NO_AUTH : EXPIRED));
            CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
            if (f->mode == 17) {
                CHECK(exchange(AUTH,b,RESULT).value == FACILITIES);
                CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
                PRINT("live account change verified");
            } else if (f->mode == 18)
                PRINT("absolute expiration verified");
            else
                PRINT("idle expiration verified");
            return;
        }
        if (f->mode == 9) {
            for (int i=0; i<5; i++) {
                drop(&w);
                delay(50);
                request = 0;
                CHECK(tls_start(&w.tls,connect_core(3000)));
                CHECK(exchange(HELLO,(struct body){.target=node_id},ACK).target == node_id);
                CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
                struct body fresh = exchange(AUTH,b,RESULT);
                CHECK(crypto_verify32(fresh.session,q.session));
                CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
                memcpy(q.session,fresh.session,32);
                CHECK(exchange(QUERY,q,RESPONSE).value == f->role);
                crypto_wipe(&fresh,sizeof(fresh));
            }
            PRINT("session reconnect verified");
        }
        if (f->mode == 19 || f->mode == 3) {
            struct body change = {.op=APPLY_VERIFIER,.target=2,.name="confirm"};
            memcpy(change.session,q.session,sizeof(change.session));
            memcpy(change.secret,f->password,sizeof(change.secret));
            if (f->mode == 19) {
                // Rotate the confirming administrator last. The server must
                // immediately invalidate even the session which requested it.
                CHECK(f->role == ADMIN);
                for (unsigned i=0; i<5; i++) {
                    change.target = (i+1)%5+1;
                    CHECK(exchange(COMMAND,change,RESULT).target == change.target);
                }
                CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
                PRINT("Password update committed and session revoked");
                crypto_wipe(&change,sizeof(change));
                crypto_wipe(&session,sizeof(session));
                crypto_wipe(&q,sizeof(q));
                crypto_wipe(&b,sizeof(b));
                crypto_wipe(f,sizeof(*f));
                return;
            }
            CHECK(exchange(COMMAND,change,ERROR_MSG).status == FORBIDDEN);
            crypto_wipe(&change,sizeof(change));
        }
        if (f->mode == 3)
            role_test(f->role,q);
        if (f->mode == 4 || f->mode == 6) {
            struct body change = q;
            change.op = SET_ACCOUNT;
            change.target = 2;
            change.value = 256 + (f->mode == 4 ? 4 : 2);
            CHECK(exchange(COMMAND,change,ERROR_MSG).status == FORBIDDEN);
            memcpy(change.name,"confirm",8);
            memcpy(change.secret,f->password,sizeof(change.secret));
            CHECK(exchange(COMMAND,change,RESULT).target == 2);
            change.op = SET_ENROLLMENT;
            change.target = 3;
            change.value = f->mode == 6;
            CHECK(exchange(COMMAND,change,RESULT).value == change.value);
            CHECK(exchange(COMMAND,change,ERROR_MSG).status == CONFLICT);
            crypto_wipe(&change,sizeof(change));
            PRINT("admin transaction verified");
        }
        if (f->mode == 7) {
            PRINT("waiting for revocation");
            long deadline = now()+7000;
            while (now() < deadline && pump(&w))
                delay(1);
            CHECK(now() < deadline);
            PRINT("active revocation verified");
            return;
        }
        q.op = LOGOUT;
        CHECK(exchange(COMMAND,q,RESULT).op == LOGOUT);
        CHECK(exchange(QUERY,q,ERROR_MSG).status == NO_AUTH);
        PRINT("session login logout verified");
        crypto_wipe(&q,sizeof(q));
        crypto_wipe(&session,sizeof(session));
    }
    crypto_wipe(&b,sizeof(b));
    crypto_wipe(f,sizeof(*f));
}

void application(long id) {
    struct fixture f;
    long n = call(TEST_INPUT,(long)&f,sizeof(f));
    if (n==sizeof(f) && f.mode==20) {
        long fd=call(SOCK_OPEN,0,0);
        CHECK(fd>0 && call3(SOCK_CONNECT,fd,2,9000)==INVALID);
        CHECK(!call(SOCK_TIMEOUT,fd,1500) && call3(SOCK_CONNECT,fd,1,9000)==IO_ERROR);
        CHECK(!call(SOCK_CLOSE,fd,0));
        PRINT("Station device path denied");
        n=MISSING;
    }
    CHECK(load_identity(id) && tls_start(&w.tls, connect_core(4000)));
    if (n == sizeof(f) && f.mode == 5) {
        long deadline = now()+4000;
        while (now() < deadline && pump(&w)) {
            CHECK(!w.tls.ready);
            delay(1);
        }
        CHECK(now() < deadline && !w.tls.ready);
        PRINT("revoked handshake rejected");
        drop(&w);
        return;
    }
    bool maintenance = n == sizeof(f) && f.mode == 19;
    if (!maintenance)
        CHECK(exchange(HELLO, (struct body){.target=1}, ERROR_MSG).status == UNENROLLED);
    CHECK(exchange(HELLO, (struct body){.target=id}, ACK).target == id);
    if (!maintenance)
        CHECK(exchange(QUERY, (struct body){.op=GET_STATUS}, ERROR_MSG).status == NO_AUTH);
    PRINT("Core identity verified");
    if (n != MISSING) {
        CHECK(n == sizeof(f));
        login_test(&f);
        drop(&w);
        return;
    }
    for (int i=0; i<6; i++) {
        CHECK(exchange(HEARTBEAT, (struct body){0}, HEARTBEAT).timestamp > 0);
        if (id == 2 && i == 2)
            break;
        delay(250);
    }
    PRINT("Core heartbeat verified");
    drop(&w);
}
