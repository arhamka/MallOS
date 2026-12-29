#pragma once
#include "graphics.h"
// Each process starts in Graphite. Only the shell reads the workstation preference.
extern bool midnight;
static inline color theme(color graphite,color legacy) {
    return midnight ? legacy:graphite;
}
#define CANVAS     theme(0x141416,0x0b1220)
#define PANEL      theme(0x1e1e20,0x111a2b)
#define CARD       theme(0x28282b,0x162238)
#define GLASS      theme(0x343437,0x23344e)
#define EDGE       theme(0x454548,0x22324d)
#define INK        theme(0x101012,0x080e19)
#define TINT       theme(0x303e54,0x123840)
#define ACCENT     theme(0x60afff,0x14b8a6)
#define HIGHLIGHT  theme(0xd6d6df,0x5eead4)
#define TEXT       theme(0xf5f5f7,0xe6edf7)
#define MUTED      theme(0xb4b4bb,0xa0b2cb)
#define OK         theme(0x30d158,0x22c55e)
#define WARN       theme(0xffb340,0xfbbf24)
#define DANGER     theme(0xff756c,0xff797c)
#define OFF        theme(0x9999a3,0x64748b)
enum { GAP = 8, CONTROL = 48 };
enum widget { FIELD, SECRET, BUTTON, NAV };
struct control {
    enum widget kind;
    box bounds;
    const char *caption;
    bool disabled;
    char text[65];
    unsigned length, caret, anchor, first;
};
struct view {
    struct control *items;
    int count, focus, hover, pressed;
    unsigned buttons;
};
struct stack {
    int x, y, width, gap;
};
box row(struct stack *, int);
void panel(box, color, color);
void status(int, int, const char *, color);
void dialog(box, const char *, const char *);
void draw_controls(struct view *);
int dispatch(struct view *, struct event);
void clear(struct control *);

// The first twelve symbols follow the Command Center's page order.
enum symbol {
    I_HOME,I_PLAN,I_CAMERA,I_DOOR,I_ALERT,I_SHOP,I_POWER,I_LIGHT,I_PA,I_STOCK,I_REPORT,
    I_ADMIN,I_TWIN,I_PULSE,I_SETTINGS,I_BELL,I_USER,I_SIGNAL,I_SHIELD,I_SEARCH,I_FILTER,
    I_EXPAND,I_COLLAPSE,I_PLUS,I_MINUS,I_ROTATE,I_RESET,I_ONLINE,I_OFFLINE,I_EYE,I_CLOSE,
    I_MENU,I_LEFT,I_RIGHT,I_UP,I_DOWN,I_LAYERS,I_LOCK,I_CHECK,I_CLOCK,SYMBOL_COUNT
};
enum { ICON_SIZE=20 };
void icon(enum symbol, int, int, color);
enum { RADIUS=11, SHEET_RADIUS=20, INSET=16, SHADOW=6, FAST_TICKS=55, SLIDE_TICKS=100 };
color blend(color,color,unsigned);
void rounded(box,int,color,color,color,unsigned);
void floating(box,color);
void toggle(int,int,bool,bool);
void slider(box,unsigned,color);
extern bool reduced_motion;
unsigned ease(long,long,unsigned);
