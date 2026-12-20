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
