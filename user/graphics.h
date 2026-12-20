#pragma once
#include "runtime.h"
typedef unsigned color;
typedef struct area box;
struct surface {
    color *pixels;
    int w, h;
};
extern struct surface canvas;
enum face { SMALL, BODY, BOLD, TITLE };
void graphics(void);
void present(box);
void pixel(int, int, color);
void fill(box, color);
void border(box, color);
void line(int, int, int, int, color);
void bitmap(int, int, const unsigned char *, int, int, color);
int measure(const char *, enum face);
void label(int, int, const char *, enum face, color);
enum { CURSOR_W = 9, CURSOR_H = 18 };
box cursor_bounds(int, int);
void cursor(int, int);
