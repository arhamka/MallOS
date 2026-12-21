#pragma once
#include "runtime.h"
typedef unsigned color;
typedef struct area box;
struct surface {
    color *pixels;
    int w, h;
};
extern struct surface canvas;
enum face { SMALL, BODY, BOLD, TITLE, MEDIUM, METRIC, FACES };
void graphics(void);
void present(box);
void pixel(int, int, color);
void fill(box, color);
void border(box, color);
void line(int, int, int, int, color);
void bitmap(int, int, const unsigned char *, int, int, color);
int measure(const char *, enum face);
void label(int, int, const char *, enum face, color);
void caption(int, int, int, const char *, enum face, color);
int paragraph(box, const char *, enum face, color);
enum { CURSOR_W = 9, CURSOR_H = 18 };
box cursor_bounds(int, int);
void cursor(int, int);
void fit_workspace(void);
void workspace_pointer(struct event *);
