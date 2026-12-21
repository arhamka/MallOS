#include "events.h"
#include <string.h>

// Publish only committed summaries, never a mutation payload. A non-admin
// sees their own events on this station and public connection transitions.
static bool visible(const struct entry *e, unsigned node, unsigned user, bool global) {
    if (e->action>=PRODUCT_ADD && e->action<=PRODUCT_ARCHIVE)
        return users[user].role==TENANT && users[user].shop==e->operation;
    if (e->action == SEEN || e->action == AUDIT_READ)
        return false;
    if ((e->action>=STATE_CHANGE && e->action<=OUTCOME) || e->action==DEVICE_POLICY ||
        e->action==TIMER_EDIT || e->action==TIMER_MISSED) {
        unsigned role=users[user].role;
        if (places[e->target].kind>=METER)
            return facility_access(role,places[e->target].kind);
        if (role==FACILITIES)
            return places[e->target].kind==DOOR && (e->action==STATE_CHANGE || e->action==DEVICE_POLICY ||
        e->action==TIMER_EDIT || e->action==TIMER_MISSED);
        return role==ADMIN || role==SECURITY || role==MANAGER;
    }
    if (e->action==SHOP_EDIT) return true;
    if (global && users[user].role == ADMIN)
        return true;
    if (e->action == STARTED)
        return true;
    if (e->node != node)
        return false;
    return e->actor == user || e->action == ONLINE_EVENT || e->action == OFFLINE_EVENT;
}
struct body event_data(const struct entry *e) {
    struct body b = {.op=e->action,.status=e->result,.target=e->node,.value=e->actor,
                     .after=e->seq,.timestamp=e->time};
    if (e->action==SHOP_EDIT) {
        b.target=e->target;
        b.value=0;
    }
    const char *name = e->action==VIEWED && e->operation==EXPORT_FRAME ?
        "Frame export authorized":description(e->action);
    if (e->action>=PRODUCT_ADD && e->action<=PRODUCT_ARCHIVE) {
        b.target=e->target;
        b.value=e->result;
        b.status=SUCCESS;
        if (b.value==ALERT_LOW) name="Low stock";
        if (b.value==ALERT_EMPTY) name="Out of stock";
        if (b.value==ALERT_CLEARED) name="Stock alert cleared";
    }
    memcpy(b.detail,name,strlen(name));
    if ((e->action>=STATE_CHANGE && e->action<=OUTCOME) || e->action==DEVICE_POLICY ||
        e->action==TIMER_EDIT || e->action==TIMER_MISSED) {
        b.target=e->target;
        char *end=b.detail+strlen(name);
        *end++=' ';
        memcpy(end,places[e->target].name,strlen(places[e->target].name));
    }
    return b;
}
bool next_event_after(struct body *out, uint64_t *cursor, unsigned node, unsigned user, bool global) {
    if (!user || *cursor > sequence)
        return false;
    if (sequence-*cursor > HISTORY) {
        *cursor = sequence;
        *out = (struct body){.op=SNAPSHOT,.after=sequence,.target=node,
                             .timestamp=call(WALL_TIME,0,0),.value=users[user].role,
                             .detail="History rolled over. Station online."};
        return true;
    }
    while (*cursor < sequence) {
        const struct entry *e = &history[++*cursor%HISTORY];
        if (e->seq == *cursor && visible(e,node,user,global)) {
            *out = event_data(e);
            return true;
        }
    }
    return false;
}
