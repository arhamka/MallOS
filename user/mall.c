#include "db.h"
#include <string.h>

struct place places[MAX_PLACES+1];
unsigned place_count;
bool sealed, extended;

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
    if ((p->kind==MALL)!=(!count) || p->kind<MALL || p->kind>SPEAKER)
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
    if (p->kind==METER ? (!p->category || p->unit<=p->category) : (p->category || p->unit))
        return false;
    if (p->kind>=METER) {
        if (count<BASE_PLACES || count>=EXTENDED_PLACES ||
            p->kind!=METER+(count-BASE_PLACES)%3 || p->adapter!=p->kind-4 ||
            p->w!=1 || p->h!=1 || p->flags>PROTECTED ||
            (p->kind==METER ? p->flags!=0 : !p->flags))
            return false;
        unsigned area=(count-BASE_PLACES)/3;
        unsigned index=0;
        for (unsigned i=0;i<BASE_PLACES;i++) {
            const struct place *z=previous+i;
            if (z->kind==ZONE && (!strcmp(z->name,"Crosswalk") || !strcmp(z->name,"South corridor"))
                && index++==area)
                return p->zone==z->id;
        }
        return false;
    }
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
        return !place_count || (sealed && (place_count<=BASE_PLACES || extended));
    bool upgrade=plan.version==2;
    if (n<12 || memcmp(plan.magic,"MALL",4) || (plan.version!=1 && !upgrade) ||
        !plan.count || plan.count>MAX_PLACES || n!=12+48L*plan.count || place_count>plan.count ||
        (upgrade && plan.count!=EXTENDED_PLACES) || (!upgrade && sealed && place_count!=plan.count) ||
        (upgrade && sealed && place_count<BASE_PLACES) || (!upgrade && extended))
        return false;
    for (unsigned i=0; i<plan.count; i++)
        if (((plan.rows[i].kind>=METER)!=(upgrade && i>=BASE_PLACES)) ||
            !valid_place(plan.rows+i,plan.rows,i) ||
            (i<place_count && memcmp(places+i+1,plan.rows+i,sizeof(struct place))))
            return false;
    for (unsigned u=1; u<USERS; u++) {
        if (!users[u].shop)
            continue;
        unsigned j=0;
        while (j<plan.count && (plan.rows[j].kind!=SHOP || plan.rows[j].unit!=users[u].shop))
            j++;
        if (j==plan.count)
            return false;
    }
    unsigned base=upgrade ? BASE_PLACES:plan.count;
    for (unsigned i=place_count; i<base; i++)
        if (!commit(&(struct record){.action=PLACE_ADDED,.target=i+1,.operation=1,
                                     .data.place=plan.rows[i]}))
            return false;
    if (!sealed && !commit(&(struct record){.action=PLAN_READY,.target=place_count,.operation=1}))
        return false;
    if (upgrade && !extended) {
        for (unsigned i=place_count;i<plan.count;i++)
            if (!commit(&(struct record){.action=AREA_ADDED,.target=i+1,.operation=2,
                                         .data.place=plan.rows[i]}))
                return false;
        if (!commit(&(struct record){.action=AREAS_READY,.target=place_count,.operation=2}))
            return false;
    }
    print("MallDB plan v%u places=%u",plan.version,place_count);
    return true;
}

struct listing listings[MAX_PLACES+1];

static bool valid_info(const struct listing *l) {
    if (l->open>1 || l->from>=l->until || l->until>1440 || !l->contact[0] ||
        l->contact[0]==' ' || l->contact[sizeof(l->contact)-1]) return false;
    for (const char *p=l->contact;*p;p++)
        if (*p<32 || *p>126) return false;
    return true;
}
static bool may_edit(unsigned user,const struct listing *l) {
    const struct account *a=users+user;
    if (!a->enabled) return false;
    if (a->role==ADMIN || a->role==MANAGER) return true;
    const struct listing *old=listings+l->id;
    return a->role==TENANT && a->shop==places[l->id].unit &&
        old->open==l->open && old->from==l->from && old->until==l->until;
}
bool valid_listing(const struct record *r) {
    const struct listing *l=&r->data.listing;
    return extended && l->id==r->target && l->id<=place_count && places[l->id].kind==SHOP &&
        l->version==r->seq && !l->tenant && valid_info(l) &&
        (r->actor ? r->operation==EDIT_SHOP && may_edit(r->actor,l) : !listings[l->id].version);
}
bool directory_init(void) {
    if (!extended) return true;
    for (unsigned id=1;id<=place_count;id++) {
        const struct place *p=places+id;
        if (p->kind!=SHOP || listings[id].version) continue;
        struct listing l={.id=id,.version=sequence+1,.open=p->flags,
            .from=600,.until=p->category==5 ? 1380:1260,.contact="Unit desk ext. "};
        decimal(l.contact+strlen(l.contact),1000+p->unit);
        if (!commit(&(struct record){.action=SHOP_EDIT,.target=id,.data.listing=l}))
            return false;
    }
    return true;
}
unsigned directory_page(const struct body *q,struct body *page,unsigned user) {
    if (!extended) return UNAVAILABLE;
    if (q->target>place_count || q->status || q->value || q->after || q->timestamp)
        return BAD_FRAME;
    unsigned i=q->target;
    while (i<place_count && page->value<3) {
        struct listing l=listings[++i];
        if (!l.version) continue;
        const struct account *a=users+user;
        if (a->role==ADMIN || a->role==MANAGER || (a->role==TENANT && a->shop==places[i].unit))
            for (unsigned j=1;j<USERS;j++)
                if (users[j].shop==places[i].unit && users[j].enabled) {
                    l.tenant=j;
                    break;
                }
        memcpy(page->data+sizeof(l)*page->value++,&l,sizeof(l));
    }
    page->target=i<place_count ? i:0;
    return SUCCESS;
}
unsigned edit_listing(const struct body *q,unsigned user,unsigned node) {
    unsigned id=q->target;
    if (!extended || id>place_count || !listings[id].version ||
        strcmp(q->name,"confirm") || strlen(q->secret)>=sizeof(listings[id].contact) ||
        q->timestamp>1440) return BAD_FRAME;
    struct listing l={.id=id,.version=sequence+1,.open=q->value,.from=q->status,.until=q->timestamp};
    memcpy(l.contact,q->secret,strlen(q->secret));
    if (!may_edit(user,&l)) return FORBIDDEN;
    if (!valid_info(&l)) return BAD_FRAME;
    if (q->after!=listings[id].version) return CONFLICT;
    return commit(&(struct record){.action=SHOP_EDIT,.operation=q->op,.actor=user,.station=node,
        .target=id,.data.listing=l}) ? SUCCESS:UNAVAILABLE;
}
