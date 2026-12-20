#include "db.h"
#include <string.h>

// Each unit owns a fixed ID range. IDs and SKUs are never recycled.
struct book {
    unsigned count,moved;
    struct product goods[PRODUCT_LIMIT];
    struct movement moves[MOVEMENTS];
};
static struct book books[UNIT_COUNT+1];
unsigned product_count;

static unsigned unit_for(unsigned user) {
    const struct account *a=users+user;
    return a->role==TENANT && a->enabled && a->shop<=UNIT_COUNT ? a->shop:0;
}
static unsigned first_id(unsigned shop) {
    return (shop-1)*PRODUCT_LIMIT+1;
}
static bool unique(const struct product *p) {
    const struct book *book=books+p->shop;
    for (unsigned i=0;i<book->count;i++) {
        const struct product *old=book->goods+i;
        if (old->id!=p->id && !strcmp(old->sku,p->sku)) return false;
    }
    return true;
}
bool valid_stock(const struct record *r) {
    const struct product *p=&r->data.product;
    if (!extended || !p->shop || p->shop>UNIT_COUNT || p->shop!=r->operation ||
        p->id!=r->target || p->version!=r->seq || p->editor!=r->actor || p->modified!=r->time ||
        (r->actor ? unit_for(r->actor)!=p->shop : r->action!=PRODUCT_ADD || r->station) ||
        !valid_product(p) || p->status!=(r->action==PRODUCT_ARCHIVE ?
            RETIRED:stock_state(p->stock,p->threshold))) return false;
    const struct book *book=books+p->shop;
    unsigned index=p->id-first_id(p->shop);
    if (r->action==PRODUCT_ADD)
        return index==book->count && index<PRODUCT_LIMIT && p->creator==r->actor &&
            p->created==r->time && has_unit(p->shop) && unique(p);
    if (index>=book->count) return false;
    const struct product *old=book->goods+index;
    if (old->status==RETIRED || old->created!=p->created || old->creator!=p->creator)
        return false;
    if (r->action==PRODUCT_EDIT)
        return old->stock==p->stock && unique(p);
    if (old->category!=p->category || old->threshold!=p->threshold || old->price!=p->price ||
        strcmp(old->name,p->name) || strcmp(old->sku,p->sku)) return false;
    if (r->action==PRODUCT_ARCHIVE) return !old->stock && !p->stock;
    return r->action==STOCK_ADDED ? old->stock<p->stock : old->stock>p->stock;
}
void stock_apply(const struct record *r) {
    const struct product *p=&r->data.product;
    struct book *book=books+p->shop;
    struct product *old=book->goods+(p->id-first_id(p->shop));
    if (r->action==PRODUCT_ADD) {
        book->count++;
        product_count++;
    }
    if (r->action==PRODUCT_ADD || old->stock!=p->stock)
        book->moves[book->moved++%MOVEMENTS]=(struct movement){
            p->id,p->version,p->modified,p->editor,old->stock,p->stock,r->action,p->status};
    // Publish only transitions. Re-reading or editing an already low item
    // must not generate repeated low-stock notifications.
    if (old->status!=p->status) {
        unsigned transition=p->status==EMPTY ? ALERT_EMPTY:p->status==LOW ? ALERT_LOW :
            (old->status==LOW || old->status==EMPTY) ? ALERT_CLEARED:ALERT_NONE;
        history[r->seq%HISTORY].result=transition;
    }
    *old=*p;
}
static unsigned store_product(struct product p,unsigned action,unsigned user,unsigned node) {
    p.version=sequence+1;
    p.editor=user;
    p.status=action==PRODUCT_ARCHIVE ? RETIRED:stock_state(p.stock,p.threshold);
    if (action==PRODUCT_ADD) p.creator=user;
    return commit(&(struct record){.action=action,.actor=user,.station=node,
        .target=p.id,.operation=p.shop,.data.product=p}) ? SUCCESS:UNAVAILABLE;
}
bool inventory_init(void) {
    if (!extended) return true;
    static const struct product catalog[][3]={
        {{.sku="LB-01",.name="Cotton scarf"},{.sku="LB-02",.name="Linen shirt"},{.sku="LB-03",.name="Canvas cap"}},
        {{.sku="IR-01",.name="Silk tie"},{.sku="IR-02",.name="Denim jacket"},{.sku="IR-03",.name="Belt"}},
        {{.sku="KL-01",.name="USB cable"},{.sku="KL-02",.name="Desk lamp"},{.sku="KL-03",.name="Mouse pad"}}
    };
    for (unsigned u=1;u<=3;u++)
        while (books[u].count<3) {
            unsigned i=books[u].count;
            struct product p=catalog[u-1][i];
            p.shop=u;
            p.id=first_id(u)+i;
            p.category=u==3 ? 4:1;
            p.price=(i+1)*125000;
            p.threshold=3;
            p.stock=i==0 ? 20:i==1 ? 3:0;
            if (store_product(p,PRODUCT_ADD,0,0)) return false;
        }
    return true;
}

unsigned stock_page(const struct body *q,struct body *b,unsigned user) {
    unsigned unit=unit_for(user);
    if (!unit || q->target!=unit) return FORBIDDEN;
    if (!extended) return UNAVAILABLE;
    const struct book *book=books+unit;
    bool products=q->op==GET_PRODUCTS;
    unsigned count=products ? book->count : book->moved>MOVEMENTS ? MOVEMENTS:book->moved;
    unsigned index=q->value;
    if (index>count || q->status || q->timestamp || q->after) return BAD_FRAME;
    b->status=unit;
    while (index<count && b->value<(products ? 2u:6u)) {
        if (products)
            memcpy(b->data+b->value*sizeof(struct product),book->goods+index,sizeof(struct product));
        else
            memcpy(b->data+b->value*sizeof(struct movement),
                book->moves+(book->moved-index-1)%MOVEMENTS,sizeof(struct movement));
        b->value++;
        index++;
    }
    b->target=index<count ? index:0;
    return SUCCESS;
}
unsigned change_stock(const struct body *q,unsigned user,unsigned node,unsigned *id) {
    unsigned unit=unit_for(user);
    if (!unit) return FORBIDDEN;
    if (!extended) return UNAVAILABLE;
    const struct book *book=books+unit;
    unsigned first=first_id(unit);
    struct product p={.shop=unit};
    if (q->op==CREATE_PRODUCT) {
        if (q->target!=unit) return FORBIDDEN;
        if (book->count==PRODUCT_LIMIT) return UNAVAILABLE;
        if (q->after) return BAD_FRAME;
        p.id=first+book->count;
        p.stock=q->value;
    } else {
        unsigned index=q->target-first;
        if (index>=book->count) return FORBIDDEN;
        p=book->goods[index];
        if (q->after!=p.version) return CONFLICT;
        if (p.status==RETIRED) return BAD_STATE;
    }
    *id=p.id;
    if (q->op==EDIT_PRODUCT || q->op==CREATE_PRODUCT) {
        if (strlen(q->name)>=sizeof(p.sku) || strlen(q->secret)>=sizeof(p.name) ||
            (q->op==EDIT_PRODUCT && q->value)) return BAD_FRAME;
        memcpy(p.sku,q->name,sizeof(p.sku));
        memcpy(p.name,q->secret,sizeof(p.name));
        p.category=q->status;
        p.price=(unsigned)q->timestamp;
        p.threshold=q->timestamp>>32;
        if (!valid_product(&p)) return BAD_FRAME;
        if (!unique(&p)) return CONFLICT;
        return store_product(p,q->op==EDIT_PRODUCT ? PRODUCT_EDIT:PRODUCT_ADD,user,node);
    }
    if (strcmp(q->name,"confirm") || q->secret[0] || q->timestamp || q->status)
        return BAD_FRAME;
    if (q->op==ARCHIVE_PRODUCT) {
        if (q->value || p.stock) return BAD_STATE;
        return store_product(p,PRODUCT_ARCHIVE,user,node);
    }
    bool add=q->op==ADD_STOCK;
    if (!q->value || q->value>(add ? MAX_STOCK-p.stock:p.stock)) return BAD_FRAME;
    p.stock=add ? p.stock+q->value:p.stock-q->value;
    return store_product(p,add ? STOCK_ADDED:STOCK_REMOVED,user,node);
}
