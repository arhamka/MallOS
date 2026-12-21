#pragma once
#include "graphics.h"
enum palette {
    NAVY = 0x0b1220,
    PANEL = 0x111a2b,
    CARD = 0x162238,
    EDGE = 0x22324d,
    TEAL = 0x14b8a6,
    CYAN = 0x5eead4,
    BLUE = 0x3b82f6,
    TEXT = 0xe6edf7,
    MUTED = 0xa0b2cb,
    OK = 0x22c55e,
    WARN = 0xfbbf24,
    OFF = 0x64748b
};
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
enum { RADIUS=11, SHEET_RADIUS=20, INSET=16, SHADOW=6, FAST_TICKS=55, SLIDE_TICKS=100,
       DANGER=0xff797c, INK=0x080e19, TINT=0x123840, GLASS=0x23344e };
color blend(color,color,unsigned);
void rounded(box,int,color,color,color,unsigned);
void floating(box,color);
void toggle(int,int,bool,bool);
void slider(box,unsigned,color);
extern bool reduced_motion;
unsigned ease(long,long,unsigned);
