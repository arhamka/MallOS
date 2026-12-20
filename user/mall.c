#include "db.h"
#include <string.h>

struct place places[MAX_PLACES+1];
unsigned place_count;
bool sealed;

static bool inside(const struct place *p,const struct place *z) {
    return p->w && p->h && p->x>=z->x && p->y>=z->y &&
           p->x+p->w<=z->x+z->w && p->y+p->h<=z->y+z->h;
}
// Previous points to the first row. IDs are dense and topologically ordered.
bool valid_place(const struct place *p,const struct place *previous,unsigned count) {
    if (count>=MAX_PLACES || p->id!=count+1 || !p->name[0] || p->name[23])
        return false;
    for (unsigned i=0; i<23; i++)
        if (p->name[i] && (p->name[i]<32 || p->name[i]>126))
            return false;
    if ((p->kind==MALL)!=(!count) || p->kind<MALL || p->kind>DOOR)
        return false;
    if (p->kind<=FLOOR) {
        if (p->zone || p->floor || p->x || p->y || p->w!=(p->kind==FLOOR ? PLAN_WIDTH:0) ||
            p->h!=(p->kind==FLOOR ? PLAN_HEIGHT:0))
            return false;
    } else {
        if (!p->floor || p->floor>count || previous[p->floor-1].kind!=FLOOR ||
            !inside(p,previous+p->floor-1))
            return false;
        if (p->kind==ZONE) {
            if (p->zone)
                return false;
        } else if (!p->zone || p->zone>count || previous[p->zone-1].kind!=ZONE ||
                   previous[p->zone-1].floor!=p->floor || !inside(p,previous+p->zone-1))
            return false;
    }
    if (p->kind==SHOP) {
        for (unsigned i=0; i<count; i++)
            if (previous[i].unit==p->unit)
                return false;
        return p->unit && p->category && p->category<=5 && p->flags<=1 && !p->adapter;
    }
    if (p->category || p->unit)
        return false;
    if (p->kind==DOOR)
        return p->adapter==2 && (p->flags==OPERABLE || p->flags==PROTECTED);
    return !p->flags && p->adapter==(p->kind==CAMERA);
}
bool has_unit(unsigned unit) {
    for (unsigned i=1; i<=place_count; i++)
        if (places[i].kind==SHOP && places[i].unit==unit)
            return true;
    return false;
}
bool migrate(void) {
    static struct plan plan;
    long n=call(MALL_CONFIG,(long)&plan,sizeof(plan));
    if (n==MISSING)
        return !place_count || sealed;
    if (n<12 || memcmp(plan.magic,"MALL",4) || plan.version!=1 || plan.count>MAX_PLACES ||
        !plan.count || n!=12+48L*plan.count || place_count>plan.count ||
        (sealed && place_count!=plan.count))
        return false;
    for (unsigned i=0; i<plan.count; i++)
        if (!valid_place(plan.rows+i,plan.rows,i) ||
            (i<place_count && memcmp(places+i+1,plan.rows+i,sizeof(struct place))))
            return false;
    for (unsigned u=1; u<USERS; u++) {
        if (!users[u].shop)
            continue;
        unsigned j=0;
        while (j<plan.count && plan.rows[j].unit!=users[u].shop)
            j++;
        if (j==plan.count)
            return false;
    }
    for (unsigned i=place_count; i<plan.count; i++)
        if (!commit(&(struct record){.action=PLACE_ADDED,.target=i+1,.operation=plan.version,
                                     .data.place=plan.rows[i]}))
            return false;
    if (!sealed && !commit(&(struct record){.action=PLAN_READY,.target=place_count,.operation=1}))
        return false;
    print("MallDB plan v1 places=%u",place_count);
    return true;
}
