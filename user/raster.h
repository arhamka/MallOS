#pragma once
#include "graphics.h"

// Plan axes x and y, elevation z. All external coordinates are integral.
struct point3 { int x,y,z; };
struct camera3 { int yaw, tilt, scale, pan_x, pan_y; bool ortho; };
struct sample3 { unsigned depth; unsigned id; };
struct vector3 { float x,y,z; };
struct viewport {
    struct surface surface;
    box bounds;
    struct sample3 *buffer;
    struct vector3 axis[3];
    float focus,cx,cy;
    bool ortho;
    unsigned triangles;
};
bool begin3(struct viewport *,struct surface,box,struct sample3 *,size_t,struct camera3);
void half_scale3(struct viewport *);
void triangle3(struct viewport *,struct point3,struct point3,struct point3,color,unsigned);
void block3(struct viewport *,struct point3,struct point3,color,unsigned);
void marker3(struct viewport *,struct point3,int,color,color,unsigned);
unsigned pick3(const struct viewport *,int,int);
bool raster_checks(void);
