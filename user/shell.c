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

static void brand(int a, int b) {
    for (int j = 0; j < 3; j++)
        for (int i = -18; i <= 18; i++) {
            int d = i < 0 ? -i : i;
            fill((box){a + 18 + i, b + 9 * j + d / 2, 1, 5}, j == 0   ? CYAN
                                                             : j == 1 ? TEAL
                                                                      : 0x237b90);
        }
    label(a + 50, b - 1, "MallOS", TITLE, TEXT);
}

// Orthographic floor plates and tenant footprints on a 2:1 grid.
static int ox, oy;
static void slab(int a, int b, int w, int h, int level, int depth, color top, color side,
                 color edge) {
    int sx = ox + 2 * (a - b), sy = oy + a + b - level;
    for (int i = depth; i >= 0; i--) {
        for (int j = 0; j <= w; j++)
            line(sx + j * 2, sy + j + i, sx + j * 2 - h * 2, sy + j + i + h, i ? side : top);
    }
    int right = sx + w * 2, left = sx - h * 2, corner = right - 2 * h;
    line(sx, sy, right, sy + w, edge);
    line(sx, sy, left, sy + h, edge);
    line(left, sy + h, corner, sy + w + h, edge);
    line(right, sy + w, corner, sy + w + h, edge);
    line(corner, sy + w + h, corner, sy + w + h + depth, edge);
}
static void illustration(void) {
    int l = x - 510, t = y;
    panel((box){l, t, 470, 460}, 0x0e2033, EDGE);
    for (int j = 12; j < 456; j += 16)
        for (int i = 8; i < 478; i += 16)
            pixel(l + i, t + j, 0x345268);
    ox = l + 235;
    oy = t + 130;
    for (int i = -3; i <= 3; i++) {
        line(ox - 144 + 24 * i, oy + 12 * i, ox + 144 + 24 * i, oy + 144 + 12 * i, 0x19354a);
        line(ox + 144 - 24 * i, oy + 12 * i, ox - 144 - 24 * i, oy + 144 + 12 * i, 0x19354a);
    }
    for (int z = 0; z <= 72; z += 36) {
        slab(0, 0, 94, 94, z, 7, 0x16394d, 0x0b273c, z == 72 ? CYAN : 0x35849a);
        for (int i = 0; i < 3; i++) {
            slab(4 + i * 29, 4, 26, 18, z + 8, 8, 0x20506a, 0x173f56, 0x4290a4);
            slab(4 + i * 29, 72, 26, 18, z + 8, 8, z == 72 && i == 1 ? 0x117d7e : 0x20506a,
                 0x173f56, z == 72 ? CYAN : 0x4290a4);
        }
        slab(4, 26, 18, 42, z + 8, 8, 0x1c475e, 0x123a50, 0x4290a4);
        slab(72, 26, 18, 42, z + 8, 8, 0x1c475e, 0x123a50, 0x4290a4);
        slab(33, 33, 28, 28, z + 3, 3, 0x0e293c, 0x16394d, 0x29898c);
    }
    label(l + 32, t + 344, "MALL OPERATIONS", BOLD, CYAN);
    label(l + 32, t + 378, station, measure(station, TITLE) <= 410 ? TITLE : BOLD, TEXT);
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
    fill((box){0, 0, canvas.w, canvas.h}, NAVY);
    if (canvas.h >= 620) {
        brand(44, 24);
        status(canvas.w - 390, 30, client.secure ? "TLS verified" : "System ready", OK);
        status(canvas.w - 230, 30, client.status, client.stale ? WARN : client.secure ? OK : OFF);
        line(0, 78, canvas.w - 1, 78, EDGE);
    }
    if (wide)
        illustration();
    panel((box){x - 40, y, width + 80, 460}, PANEL, EDGE);
    label(x, y + 29, canvas.h >= 620 ? "Workstation login" : "MallOS   /   Workstation", TITLE,
          TEXT);
    label(x, y + 96, "Username", BOLD, TEXT);
    label(x, y + 188, "Password", BOLD, TEXT);
    if (canvas.h >= 620) {
        line(0, canvas.h - 58, canvas.w - 1, canvas.h - 58, EDGE);
        label(44, canvas.h - 39, "MallOS   /   M6 development build", SMALL, MUTED);
        const char *s = client.node ? identity : "Workstation";
        label(canvas.w - 44 - measure(s, SMALL), canvas.h - 39, s, SMALL, MUTED);
    }
}
static void form(void) {
    controls[2].disabled = client.busy;
    controls[2].caption = client.busy ? "Signing in..." : "Log in";
    draw_controls(&login);
    fill((box){x, y + 360, width, 72}, PANEL);
    if (notice && canvas.h >= 620) {
        color ink = client.busy ? CYAN : WARN;
        fill((box){x,y+372,7,7},ink);
        label(x+16, y + 365, notice, BODY, ink);
    }
    if (canvas.h >= 620)
        label(x, y + 402, client.node ? "Core Server    /    10.77.0.1    /    TCP 8443" : "Network not configured.", SMALL, MUTED);
    else
        label(x, y + 366, notice ? notice : "Ready    Network offline",
              SMALL, notice ? WARN : MUTED);
}
static void submit(void) {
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
    fill((box){0,0,canvas.w,canvas.h},NAVY);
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
    fill((box){16,140,250,46},0x123840);
    fill((box){16,140,4,46},TEAL);
    label(32,152,"Session overview",BOLD,CYAN);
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
                                                      "LOCAL WORKSTATION",SMALL,CYAN);
    int gap = 16, w = (right-left-2*gap)/3;
    for (int i=0; i<3; i++) {
        int x = left+i*(w+gap);
        panel((box){x,202,w,92},PANEL,EDGE);
        label(x+22,219,i == 0 ? "SIGNED IN AS" : i == 1 ? "SESSION" : "CORE SERVER",SMALL,MUTED);
        label(x+22,252,i == 0 ? client.name : i == 2 ? "10.77.0.1" :
              client.stale ? "Stale" : client.busy ? "Signing out..." : "Authenticated",
              BOLD, i == 1 ? (client.stale ? WARN : CYAN) : TEXT);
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
        label(left+24,top,num,BODY,CYAN);
        label(left+166,top,stamp,BODY,MUTED);
        label(left+320,top,u->station ? source : "Core",BODY,MUTED);
        label(left+456,top,u->text,BODY,TEXT);
    }
}
static void repaint(void) {
    if (mall.enabled)
        center_draw();
    else if (client.role)
        workspace();
    else {
        frame();
        form();
    }
    present((box){0,0,canvas.w,canvas.h});
    pointer(true);
}
void application(long arg) {
    CHECK(config("/boot/assets/station", station, sizeof(station)) > 0);
    graphics();
    layout();
    client_start(arg);
    if (arg) {
        identity[3] += arg/10;
        identity[4] += arg%10;
    }
    repaint();
    PRINT("MallShell ready");
    for (;;) {
        unsigned role = client.role;
        if (client_poll()) {
            if (role != client.role) {
                center_reset();
                clear(controls);
                clear(controls+1);
                login.focus = 0;
                login.pressed = session.pressed = login.hover = session.hover = -1;
                login.buttons = session.buttons = 0;
            }
            repaint();
        }
        struct event e;
        long n = next_event(&e);
        if (n == AGAIN) {
            delay(2);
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
            if (center_event(e)) {
                repaint();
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
            if (e.type == KEY || old != v->hover || buttons != v->buttons ||
                v->pressed == 0 || v->pressed == 1) {
                form();
                present((box){x, y + 128, width, 308});
            }
        }
        pointer(true);
    }
}
