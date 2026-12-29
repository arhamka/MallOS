#include "ui.h"
#include "surface.h"
bool midnight;
box row(struct stack *s, int height) {
    box r = {s->x, s->y, s->width, height};
    s->y += height + s->gap;
    return r;
}
void panel(box b, color bg, color edge) {
    bool raised=b.h>70 && bg!=CANVAS;
    rounded(b,raised ? 17:RADIUS,raised ? blend(bg,TEXT,6):bg,bg,edge,256);
}
void status(int x, int y, const char *s, color c) {
    rounded((box){x-1, y + 5, 10, 10},5,c,c,c,256);
    label(x + 16, y, s, SMALL, TEXT);
}
void dialog(box b, const char *title, const char *message) {
    floating(b,CARD);
    label(b.x + 16, b.y + 14, title, BOLD, TEXT);
    label(b.x + 16, b.y + 44, message, SMALL, MUTED);
}
void clear(struct control *c) {
    volatile char *p = c->text;
    for (unsigned i = 0; i < sizeof(c->text); i++)
        p[i] = 0;
    c->length = c->caret = c->anchor = c->first = 0;
}
static int hit(struct view *v, int x, int y) {
    for (int i = 0; i < v->count; i++) {
        box b = v->items[i].bounds;
        if (!v->items[i].disabled && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
            return i;
    }
    return -1;
}
static void step(struct view *v, int delta) {
    for (int i = 0; i < v->count; i++) {
        v->focus = (v->focus + delta + v->count) % v->count;
        if (!v->items[v->focus].disabled)
            return;
    }
}
static bool action(const struct control *c) {
    return c->kind == BUTTON || c->kind == NAV;
}
// Both hit testing and painting use the same scroll origin and glyph metrics.
static void offsets(struct control *c, int *offset) {
    offset[0] = 0;
    for (unsigned i = 0; i < c->length; i++) {
        char one[2] = {c->text[i], 0};
        offset[i + 1] = offset[i] + (c->kind == SECRET ? 13 : measure(one, BODY));
    }
    if (c->first > c->caret)
        c->first = c->caret;
    int room = c->bounds.w - 40;
    while (c->first < c->caret && offset[c->caret] - offset[c->first] > room)
        c->first++;
    while (c->first && offset[c->length] - offset[c->first - 1] <= room)
        c->first--;
}
static unsigned caret_at(struct control *c, int x) {
    int offset[65];
    offsets(c, offset);
    int target = x - c->bounds.x - 16 + offset[c->first];
    for (unsigned i = 0; i < c->length; i++)
        if (2 * target < offset[i] + offset[i + 1])
            return i;
    return c->length;
}
// Return an activated control index, or -1 for changes local to this view.
int dispatch(struct view *v, struct event e) {
    if (e.type == POINTER) {
        int i = v->hover = hit(v, e.x, e.y);
        bool held = v->buttons & 1;
        v->buttons = e.buttons;
        if (!held && (e.buttons & 1)) {
            v->pressed = i;
            if (i >= 0)
                v->focus = i;
        }
        if (v->pressed >= 0 && !action(v->items + v->pressed)) {
            struct control *field = v->items + v->pressed;
            field->caret = caret_at(field, e.x);
            if (!held)
                field->anchor = field->caret;
        }
        if (held && !(e.buttons & 1)) {
            int old = v->pressed;
            v->pressed = -1;
            if (i >= 0 && i == old && action(v->items + i))
                return i;
        }
        return -1;
    }
    if (!e.down || e.mods & (CTRL | ALT))
        return -1;
    if (e.ch == 9) {
        step(v, e.mods & SHIFT ? -1 : 1);
        return -1;
    }
    if (v->focus < 0 || v->focus >= v->count)
        return -1;
    struct control *c = v->items + v->focus;
    if (c->disabled)
        return -1;
    if (action(c)) {
        if (e.ch == 10 || e.ch == 32)
            return v->focus;
        if (e.code == 200 || e.code == 208)
            step(v, e.code == 200 ? -1 : 1);
        return -1;
    }
    if (e.ch == 10) {
        step(v, 1);
        return -1;
    }
    unsigned lo = c->caret < c->anchor ? c->caret : c->anchor;
    unsigned hi = c->caret > c->anchor ? c->caret : c->anchor;
    if (e.code == 203 || e.code == 205) {
        if (e.code == 203)
            c->caret = lo == hi && lo ? lo - 1 : lo;
        else
            c->caret = lo == hi && hi < c->length ? hi + 1 : hi;
        c->anchor = c->caret;
        return -1;
    }
    if (e.ch != 8 && (e.ch < 32 || e.ch > 126))
        return -1;
    if (e.ch == 8 && lo == hi && lo)
        lo--;
    if (lo < hi) {
        unsigned old = c->length;
        c->length -= hi - lo;
        for (unsigned i = lo; i < c->length; i++)
            c->text[i] = c->text[i + hi - lo];
        for (unsigned i = c->length; i <= old; i++)
            c->text[i] = 0;
        c->caret = lo;
    }
    if (e.ch != 8 && c->length < 64) {
        for (unsigned i = c->length; i > c->caret; i--)
            c->text[i] = c->text[i - 1];
        c->text[c->caret++] = e.ch;
        c->text[++c->length] = 0;
    }
    c->anchor = c->caret;
    return -1;
}
static void draw_field(struct control *c, bool focus, bool hot) {
    box b = c->bounds;
    panel(b, CANVAS, focus ? ACCENT : hot ? MUTED : theme(0x505054,0x384b69));
    int x = b.x + 16, y = b.y + (b.h - 20) / 2;
    int offset[65];
    offsets(c, offset);
    if (!c->length)
        label(x + 3, y, c->caption, BODY, theme(0xa1a1a6,0x8196b3));
    for (unsigned i = c->first; i <= c->length; i++) {
        int advance = i == c->length ? 0 : offset[i + 1] - offset[i];
        if (focus && (i < c->caret) != (i < c->anchor) && x + advance <= b.x + b.w - 10)
            fill((box){x, y, advance, 22}, theme(0x355c87,0x23546a));
        if (i == c->caret && focus)
            fill((box){x, y, 2, 22}, HIGHLIGHT);
        if (i == c->length || x + advance > b.x + b.w - 10)
            break;
        if (c->kind == SECRET) {
            fill((box){x + 2, y + 8, 8, 4}, TEXT);
            fill((box){x + 4, y + 6, 4, 8}, TEXT);
        } else {
            char one[2] = {c->text[i], 0};
            label(x, y, one, BODY, TEXT);
        }
        x += advance;
    }
}
void draw_controls(struct view *v) {
    for (int i = 0; i < v->count; i++) {
        struct control *c = &v->items[i];
        // Restore the parent before compositing antialiased corners on partial repaints.
        fill(c->bounds,PANEL);
        bool focus = i == v->focus && !c->disabled, hot = i == v->hover;
        if (!action(c)) {
            draw_field(c, focus, hot);
            continue;
        }
        box b = c->bounds;
        bool nav = c->kind == NAV;
        color bg = c->disabled       ? EDGE
                   : v->pressed == i ? theme(0x4794e0,0x0d9488)
                   : hot             ? HIGHLIGHT
                   : nav             ? PANEL
                                     : ACCENT;
        rounded(b,13,v->pressed==i ? bg:blend(bg,TEXT,nav ? 4:16),bg,focus ? TEXT:bg,256);
        int x = b.x + (b.w - measure(c->caption, BOLD)) / 2;
        label(x, b.y + (b.h - 21) / 2, c->caption, BOLD,
              c->disabled   ? OFF
              : nav && !hot ? TEXT
                            : CANVAS);
    }
}
#include "icons.h"
