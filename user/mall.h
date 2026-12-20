#pragma once
#include <stdint.h>
#include <stdbool.h>
enum kind_id { MALL=1, FLOOR, ZONE, SHOP, CAMERA, DOOR };
enum { MAX_PLACES=160, PLAN_WIDTH=700, PLAN_HEIGHT=400, OPERABLE=1, PROTECTED=2 };
struct place {
    uint16_t id, kind, floor, zone, x, y, w, h, category, unit, flags, adapter;
    char name[24];
};
_Static_assert(sizeof(struct place)==48,"MALL v1");
struct plan {
    char magic[4];
    unsigned version, count;
    struct place rows[MAX_PLACES];
};
extern struct place places[MAX_PLACES+1];
extern unsigned place_count;
extern bool sealed;
bool valid_place(const struct place *p, const struct place *previous, unsigned count);
bool has_unit(unsigned unit);
bool migrate(void);
