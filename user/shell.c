#include "ui.h"
#include "client.h"
#include "permissions.h"

static struct control controls[3];
static struct view login = {controls, 3, 0, -1, -1, 0};
static int x, y, width, mx, my;
static char station[40];
#define notice client.notice
static char identity[] = "WS-00";
static bool wide;
static color under[CURSOR_H][CURSOR_W];

static void pointer(bool show) {
    box b = cursor_bounds(mx, my);
    for (int j = 0; j < b.h; j++)
        for (int i = 0; i < b.w; i++) {
            color *p = canvas.pixels + (b.y + j) * canvas.w + b.x + i;
            if (show)
                under[j][i] = *p;
            else
                *p = under[j][i];
        }
    if (show)
        cursor(mx, my);
    present(b);
}

static bool reveal;
static void brand(int a, int b) {
    for (int i=0;i<36;i++) {
        int d=i<18 ? i:35-i;
        fill((box){a+i,b+d*2/3,1,8},i<18 ? TEXT:theme(0xc2bfd8,ACCENT));
        if (d<8) fill((box){a+i,b+8+d*2/3,1,20-d},i<18 ? theme(0x898997,0x3184ac):theme(0x666378,0x3672a4));
    }
    label(a+48,b-4,"MallOS",TITLE,TEXT);
}

// Cubic control points in pixels. Keep eight fractional bits for coverage.
static int curve(int t,int a,int b,int c,int d) {
    long u=800-t;
    return (u*u*u*a+3*u*u*t*b+3*u*t*t*c+(long)t*t*t*d)/2000000;
}
static void backdrop(void) {
    for (int j=0;j<canvas.h;j++)
        fill((box){0,j,canvas.w,1},blend(theme(0x262529,0x10243d),INK,256*j/canvas.h));
    int l=x-580;
    for (int i=0;i<96;i+=2) {
        color ink=blend(theme(0xe9d9c5,0x61f4dc),theme(0xa8a0d8,0x666bfe),i*256/96);
        for (int j=0;j<800;j++) {
            int h=curve(j,252+i,500-6*i,-210+7*i,156+i);
            int fade=j<135 ? j*240/135:j>520 ? (800-j)*240/280:240;
            unsigned weight=i%8 ? fade*2/3:fade;
            int row=y+(h>>8);
            for (int k=0;k<2;k++) {
                int px=l+j,py=row+k;
                if ((unsigned)px>=(unsigned)canvas.w || (unsigned)py>=(unsigned)canvas.h)
                    continue;
                color *p=canvas.pixels+py*canvas.w+px;
                *p=blend(*p,ink,weight*(k ? h&255:256-(h&255))/256);
            }
        }
    }
    label(l+54,y+332,"Command Center",TITLE,TEXT);
    label(l+55,y+386,station,BODY,HIGHLIGHT);
}
static void layout(void) {
    wide = canvas.w >= 1080 && canvas.h >= 640;
    width = 400;
    x = (canvas.w - width + (wide ? 470 : 0)) / 2;
    y = (canvas.h - 460) / 2;
    if (canvas.h < 620)
        y = 0;
    struct stack stack = {x, y + 128, width, 44};
    controls[0] = (struct control){
        .kind = FIELD, .bounds = row(&stack, CONTROL), .caption = "Enter username"};
    controls[1] = (struct control){
        .kind = SECRET, .bounds = row(&stack, CONTROL), .caption = "Enter password"};
    stack.y -= 4;
    controls[2] =
        (struct control){.kind = BUTTON, .bounds = row(&stack, CONTROL), .caption = "Log in"};
    mx = canvas.w / 2;
    my = canvas.h / 2;
}
static void frame(void) {
    if (wide) backdrop();
    else fill((box){0,0,canvas.w,canvas.h},CANVAS);
    if (canvas.h >= 620) {
        brand(44,26);
        status(canvas.w-390,30,client.secure ? "TLS verified":"System ready",OK);
        status(canvas.w-230,30,client.status,client.stale ? WARN:client.secure ? OK:OFF);
        icon(I_SHIELD,canvas.w-424,30,client.secure ? HIGHLIGHT:MUTED);
        label(44,canvas.h-49,"MallOS    /    M7.2",SMALL,MUTED);
        const char *s=client.node ? identity:"Workstation";
        label(canvas.w-44-measure(s,SMALL),canvas.h-49,s,SMALL,MUTED);
    }
    floating((box){x-40,y,width+80,460},PANEL);
    label(x,y+24,canvas.h>=620 ? "Sign in":"MallOS   /   Workstation",TITLE,TEXT);
    if (canvas.h>=620) {
        label(x,y+64,"Use your Core Server account",BODY,MUTED);
        rounded((box){x+354,y+32,44,44},22,TINT,TINT,EDGE,256);
        icon(I_LOCK,x+366,y+44,HIGHLIGHT);
    }
    label(x,y+98,"Username",MEDIUM,TEXT);
    label(x,y+190,"Password",MEDIUM,TEXT);
}
static void form(void) {
    controls[2].disabled = client.busy;
    controls[2].caption = client.busy ? "Signing in..." : "Log in";
    controls[1].kind=reveal ? FIELD:SECRET;
    controls[1].bounds.w=350;
    draw_controls(&login);
    controls[1].kind=SECRET;
    box eye={x+356,y+220,44,48};
    fill(eye,PANEL);
    panel(eye,reveal ? TINT:CARD,reveal ? HIGHLIGHT:EDGE);
    icon(I_EYE,eye.x+12,eye.y+14,reveal ? HIGHLIGHT:MUTED);
    if (!client.busy) icon(I_RIGHT,x+358,y+322,CANVAS);
    fill((box){x, y + 360, width, 72}, PANEL);
    if (notice && canvas.h >= 620) {
        color ink = client.busy ? HIGHLIGHT : WARN;
        fill((box){x,y+372,7,7},ink);
        caption(x+16,y+365,width-16,notice,BODY,ink);
    }
    if (canvas.h >= 620)
        label(x, y + 402, client.node ? "Core Server    /    10.77.0.1    /    TCP 8443" : "Network not configured.", SMALL, MUTED);
    else
        label(x, y + 366, notice ? notice : "Ready    Network offline",
              SMALL, notice ? WARN : MUTED);
}
static void submit(void) {
    reveal=false;
    if (!controls[0].length || !controls[1].length) {
        login.focus = controls[0].length ? 1 : 0;
        notice = "Enter both username and password.";
        PRINT("Login incomplete");
    } else {
        sign_in(controls[0].text,controls[1].text);
        login.focus = 1;

    }
    clear(controls + 1);
}
static struct control logout;
static struct view session = {&logout,1,0,-1,-1,0};
static void utc(unsigned seconds, char *out) {
    for (int i=6; i>=0; i-=3) {
        unsigned v = seconds%60;
        out[i] = '0'+v/10;
        out[i+1] = '0'+v%10;
        seconds /= 60;
    }
}
static void workspace(void) {
    static const char *const roles[] = {"System Administrator","Mall Manager","Security Operator",
                                         "Facilities Operator","Tenant"};
    static const char *const modules[] = {"Overview","CCTV","Door access","Energy","Lighting",
        "Announcements","Shops","Inventory","Incidents","Reports","Administration","Diagnostics"};
    int right = canvas.w-40, left = 324;
    fill((box){0,0,canvas.w,canvas.h},CANVAS);
    fill((box){0,0,282,canvas.h},PANEL);
    brand(32,22);
    label(left,30,"WORKSTATION",SMALL,MUTED);
    label(left+128,28,identity,BOLD,TEXT);
    status(right-470,30,"TLS verified",OK);
    status(right-304,30,client.status,client.stale ? WARN : OK);
    logout.bounds = (box){right-118,18,118,42};
    logout.kind = NAV;
    logout.caption = "Log out";
    logout.disabled = client.busy;
    draw_controls(&session);
    line(0,78,canvas.w-1,78,EDGE);
    label(32,106,"WORKSPACE",SMALL,MUTED);
    fill((box){16,140,250,46},TINT);
    fill((box){16,140,4,46},ACCENT);
    label(32,152,"Session overview",BOLD,HIGHLIGHT);
    label(32,214,"PLANNED MODULES",SMALL,MUTED);
    int y = 253;
    for (int i=1; i<MODULES; i++) {
        unsigned access = rights(client.role,i);
        if (!(access & VIEW))
            continue;
        const char *scope = access & OWN ? "Own" : access & LIMITED ? "Limited" :
                            access & CHANGE ? "Edit" : access & REPORT ? "Report" : "View";
        label(32,y,modules[i],SMALL,MUTED);
        label(248-measure(scope,SMALL),y,scope,SMALL,OFF);
        y += 34;
    }
    line(32,634,248,634,EDGE);
    label(32,655,"Modules unavailable in M4",SMALL,MUTED);
    label(left,110,roles[client.role-1],TITLE,TEXT);
    char shop[20] = "SHOP  ";
    decimal(shop+6,client.shop);
    char beats[28] = "Heartbeat   #";
    decimal(beats+13,client.beats);
    if (client.beats)
        label(right-measure(beats,SMALL),161,beats,SMALL,MUTED);
    label(left,161,client.shop ? shop : client.role == 1 ? "ALL WORKSTATIONS" :
                                                      "LOCAL WORKSTATION",SMALL,HIGHLIGHT);
    int gap = 16, w = (right-left-2*gap)/3;
    for (int i=0; i<3; i++) {
        int x = left+i*(w+gap);
        panel((box){x,202,w,92},PANEL,EDGE);
        label(x+22,219,i == 0 ? "SIGNED IN AS" : i == 1 ? "SESSION" : "CORE SERVER",SMALL,MUTED);
        label(x+22,252,i == 0 ? client.name : i == 2 ? "10.77.0.1" :
              client.stale ? "Stale" : client.busy ? "Signing out..." : "Authenticated",
              BOLD, i == 1 ? (client.stale ? WARN : HIGHLIGHT) : TEXT);
    }
    panel((box){left,320,right-left,353},PANEL,EDGE);
    label(left+24,341,"Server events",BOLD,TEXT);
    status(right-160,342,client.stale ? "Stale" : client.live ? "Live" : "Synchronizing",
           client.stale || !client.live ? WARN : OK);
    fill((box){left+1,382,right-left-2,39},CARD);
    label(left+24,392,"SEQUENCE",SMALL,MUTED);
    label(left+166,392,"UTC",SMALL,MUTED);
    label(left+320,392,"SOURCE",SMALL,MUTED);
    label(left+456,392,"ACTIVITY",SMALL,MUTED);
    for (unsigned i=0; i<5; i++) {
        const struct update *u = client.feed+i;
        if (!u->number)
            break;
        int top = 435+i*49;
        char num[12] = "#", stamp[] = "00:00:00", source[] = "WS-00";
        decimal(num+1,u->number);
        utc(u->timestamp%86400,stamp);
        source[3] += u->station/10;
        source[4] += u->station%10;
        if (i)
            line(left+24,top-14,right-24,top-14,EDGE);
        label(left+24,top,num,BODY,HIGHLIGHT);
        label(left+166,top,stamp,BODY,MUTED);
        label(left+320,top,u->station ? source : "Core",BODY,MUTED);
        label(left+456,top,u->text,BODY,TEXT);
    }
}
static void repaint(bool animation) {
    static unsigned frames,draw,copy,peak;
    static long report;
    long start=now();
    box damage={0,0,canvas.w,canvas.h};
    if (animation) pointer(false);
    bool partial=animation && center_orbit(start,&damage);
    if (mall.enabled) {
        if (!partial) center_draw();
    }
    else if (client.role)
        workspace();
    else {
        frame();
        form();
    }
    if (mall.enabled) fit_workspace();
    long painted=now();
    present(damage);
    pointer(true);
    long end=now();
    draw+=painted-start;
    copy+=end-painted;
    frames++;
    if (end-start>peak) peak=end-start;
    if (end>=report) {
        print("Paint frames=%u draw=%u copy=%u peak=%u",frames,draw,copy,peak);
        report=end+1500;
        frames=draw=copy=peak=0;
    }
}
void application(long arg) {
    CHECK(config("/boot/assets/station", station, sizeof(station)) > 0);
    graphics();
    center_preferences();
    layout();
    client_start(arg);
    if (arg) {
        identity[3] += arg/10;
        identity[4] += arg%10;
    }
    repaint(false);
    PRINT("MallShell ready");
    for (;;) {
        unsigned role = client.role;
        bool update=client_poll();
        if (update || (mall.enabled && center_tick(now()))) {
            if (role != client.role) {
                center_reset();
                clear(controls);
                clear(controls+1);
                login.focus = 0;
                login.pressed = session.pressed = login.hover = session.hover = -1;
                login.buttons = session.buttons = 0;
            }
            repaint(!update);
        }
        struct event e;
        long n = next_event(&e);
        if (n == AGAIN) {
            delay(mall.enabled && center_tick(now()+4) ? 1:client_wait());
            continue;
        }
        CHECK(n == sizeof(e));
        if ((e.type == KEY && !e.down) || (client.busy && e.type != POINTER))
            continue;
        pointer(false);
        struct view *v = client.role ? &session : &login;
        int old = v->hover;
        unsigned buttons = v->buttons;
        if (e.type == POINTER) {
            mx = e.x;
            my = e.y;
        }
        if (mall.enabled) {
            if (e.type==KEY || (e.type==POINTER && (e.buttons || e.code))) client_activity();
            workspace_pointer(&e);
            if (center_event(e)) {
                repaint(false);
                continue;
            }
        } else if (client.role) {
            if ((e.type == KEY && e.ch == 27) || dispatch(v,e) == 0)
                sign_out();
            if (old != v->hover || buttons != v->buttons) {
                draw_controls(v);
                present(logout.bounds);
            }
        } else if (!client.busy) {
            bool showing=reveal;
            reveal=e.type==POINTER && (e.buttons&1) && !(buttons&1) &&
                   mx>=x+356 && mx<x+400 && my>=y+220 && my<y+268;
            if (e.type == KEY && e.ch == 27) {
                clear(controls);
                clear(controls + 1);
                login.focus = 0;
                notice = NULL;
            } else if (e.type == KEY && e.ch == 10 && login.focus == 1)
                submit();
            else if (dispatch(&login, e) == 2)
                submit();
            else if (e.type == KEY && e.ch >= 32)
                notice = NULL;
            if (showing!=reveal || e.type == KEY || old != v->hover || buttons != v->buttons ||
                v->pressed == 0 || v->pressed == 1) {
                form();
                present((box){x, y + 128, width, 308});
            }
        }
        pointer(true);
    }
}
