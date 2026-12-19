#include "ui.h"
box row(struct stack *s, int height) {
    box r = {s->x, s->y, s->width, height};
    s->y += height + s->gap;
    return r;
}
void panel(box b, color bg, color edge) {
    fill(b, bg);
    border(b, edge);
}
void status(int x, int y, const char *s, color c) {
    fill((box){x, y + 6, 8, 8}, c);
    label(x + 16, y, s, SMALL, TEXT);
}
void dialog(box b, const char *title, const char *message) {
    panel(b, CARD, EDGE);
    label(b.x + 16, b.y + 14, title, BOLD, TEXT);
    label(b.x + 16, b.y + 44, message, SMALL, MUTED);
}
void clear(struct control *c) {
    volatile char *p = c->text;
    for (unsigned i = 0; i < sizeof(c->text); i++)
        p[i] = 0;
    c->length = c->caret = 0;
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
    if (e.code == 203 && c->caret)
        c->caret--;
    if (e.code == 205 && c->caret < c->length)
        c->caret++;
    if (e.ch == 8 && c->caret) {
        c->caret--;
        for (unsigned i = c->caret; i < c->length; i++)
            c->text[i] = c->text[i + 1];
        c->length--;
    }
    if (e.ch >= 32 && e.ch <= 126 && c->length < 64) {
        for (unsigned i = c->length; i > c->caret; i--)
            c->text[i] = c->text[i - 1];
        c->text[c->caret++] = e.ch;
        c->text[++c->length] = 0;
    }
    return -1;
}
static void draw_field(struct control *c, bool focus, bool hot) {
    box b = c->bounds;
    panel(b, NAVY, focus ? TEAL : hot ? MUTED : 0x384b69);
    int x = b.x + 16, y = b.y + (b.h - 20) / 2;
    int offset[65] = {0};
    for (unsigned i = 0; i < c->length; i++) {
        char one[2] = {c->text[i], 0};
        offset[i + 1] = offset[i] + (c->kind == SECRET ? 13 : measure(one, BODY));
    }
    unsigned first = 0;
    while (offset[c->caret] - offset[first] > b.w - 40)
        first++;
    if (!c->length)
        label(x + 3, y, c->caption, BODY, 0x8196b3);
    for (unsigned i = first; i <= c->length; i++) {
        if (i == c->caret && focus)
            fill((box){x, y, 2, 22}, CYAN);
        if (i == c->length || x + offset[i + 1] - offset[i] > b.x + b.w - 10)
            break;
        if (c->kind == SECRET) {
            fill((box){x + 2, y + 8, 8, 4}, TEXT);
            fill((box){x + 4, y + 6, 4, 8}, TEXT);
        } else {
            char one[2] = {c->text[i], 0};
            label(x, y, one, BODY, TEXT);
        }
        x += offset[i + 1] - offset[i];
    }
}
void draw_controls(struct view *v) {
    for (int i = 0; i < v->count; i++) {
        struct control *c = &v->items[i];
        bool focus = i == v->focus && !c->disabled, hot = i == v->hover;
        if (!action(c)) {
            draw_field(c, focus, hot);
            continue;
        }
        box b = c->bounds;
        bool nav = c->kind == NAV;
        color bg = c->disabled       ? EDGE
                   : v->pressed == i ? 0x0d9488
                   : hot             ? CYAN
                   : nav             ? PANEL
                                     : TEAL;
        panel(b, bg, focus ? TEXT : bg);
        int x = b.x + (b.w - measure(c->caption, BOLD)) / 2;
        label(x, b.y + (b.h - 21) / 2, c->caption, BOLD,
              c->disabled   ? OFF
              : nav && !hot ? TEXT
                            : NAVY);
    }
}
