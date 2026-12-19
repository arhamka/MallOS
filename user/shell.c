#include "ui.h"

static struct control controls[3];
static struct view login = {controls, 3, 0, -1, -1, 0};
static int x, y, width, mx, my;
static char station[40];
static const char *notice;
static bool wide;
static color under[18][13];

static void pointer(bool show) {
    for (int j = 0; j < 18 && my + j < canvas.h; j++)
        for (int i = 0; i < 13 && mx + i < canvas.w; i++) {
            color *p = canvas.pixels + (my + j) * canvas.w + mx + i;
            if (show)
                under[j][i] = *p;
            else
                *p = under[j][i];
        }
    if (show)
        cursor(mx, my);
    present((box){mx, my, 13, 18});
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
        status(canvas.w - 390, 30, "System ready", OK);
        status(canvas.w - 230, 30, "Network not configured", OFF);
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
        label(44, canvas.h - 39, "MallOS   /   M3 development build", SMALL, MUTED);
        const char *s = "Workstation";
        label(canvas.w - 44 - measure(s, SMALL), canvas.h - 39, s, SMALL, MUTED);
    }
}
static void form(void) {
    draw_controls(&login);
    fill((box){x, y + 360, width, 72}, PANEL);
    if (notice && canvas.h >= 620)
        label(x, y + 365, notice, BODY, WARN);
    if (canvas.h >= 620)
        label(x, y + 402, "Centralized authentication is planned for M4.", SMALL, MUTED);
    else
        label(x, y + 366, notice ? notice : "Ready    Network offline    Central login in M4",
              SMALL, notice ? WARN : MUTED);
}
static void submit(void) {
    if (!controls[0].length || !controls[1].length) {
        login.focus = controls[0].length ? 1 : 0;
        notice = "Enter both username and password.";
        PRINT("Login incomplete");
    } else {
        notice = "Sign-in unavailable on this build.";
        login.focus = 1;
        PRINT("Login unavailable");
    }
    clear(controls + 1);
}
void application(long arg) {
    (void)arg;
    CHECK(config("/boot/assets/station", station, sizeof(station)) > 0);
    graphics();
    layout();
    frame();
    form();
    present((box){0, 0, canvas.w, canvas.h});
    pointer(true);
    PRINT("MallShell ready");
    for (;;) {
        struct event e;
        long n = next_event(&e);
        if (n == AGAIN) {
            delay(2);
            continue;
        }
        CHECK(n == sizeof(e));
        if (e.type == KEY && !e.down)
            continue;
        pointer(false);
        int old = login.hover;
        unsigned buttons = login.buttons;
        if (e.type == POINTER) {
            mx = e.x;
            my = e.y;
        }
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
        if (e.type == KEY || old != login.hover || buttons != login.buttons) {
            form();
            present((box){x, y + 128, width, 308});
        }
        pointer(true);
    }
}
