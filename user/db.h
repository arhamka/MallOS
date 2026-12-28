#pragma once
#include "tls.h"
#include "mall.h"
#include "proto.h"
#define USERS 256
#define HISTORY 256
enum role { ADMIN=1, MANAGER, SECURITY, FACILITIES, TENANT };
static inline bool facility_access(unsigned role, unsigned kind) {
    return role==ADMIN || role==MANAGER || role==FACILITIES || (role==SECURITY && kind==SPEAKER);
}
enum action {
    CONFIGURED=1, ACCOUNT, ENROLLED, REVOKED, STARTED, ONLINE_EVENT,
    OFFLINE_EVENT, SIGNED_IN, FAILED_LOGIN, SIGNED_OUT, REFUSED, TIMED_OUT_EVENT,
    LOST, SEEN, INVALID_PEER, AUDIT_READ, SESSION_REVOKED, PLACE_ADDED, PLAN_READY,
    STATE_CHANGE, INCIDENT_OPEN, INCIDENT_ACK, INCIDENT_CLOSE, REQUESTED, OUTCOME,
    VIEWED, DEVICE_POLICY, AREA_ADDED, AREAS_READY, TIMER_EDIT, TIMER_MISSED, SHOP_EDIT,
    PRODUCT_ADD, PRODUCT_EDIT, STOCK_ADDED, STOCK_REMOVED, PRODUCT_ARCHIVE, LAST_ACTION
};
struct account {
    char name[32];
    uint8_t salt[16], hash[32];
    uint32_t role, shop, enabled, failures;
    uint64_t locked, login;
};
struct station {
    char name[32];
    uint8_t pin[32];
    uint32_t enabled, role;
    uint64_t seen;
};
struct record {
    uint32_t magic, version;
    uint64_t seq, time;
    uint32_t action, actor, station, target, result, operation;
    union {
        struct station device;
        struct account user;
        struct place place;
        struct schedule timer;
        struct listing listing;
        struct product product;
        struct { struct state snapshot; unsigned edge; } control;
        struct state state;
        struct { struct state snapshot; unsigned watts, limit; } alert;
        struct { uint64_t locked; uint32_t failures; } login;
        struct { uint32_t interval, idle, lifetime; } config;
        uint8_t raw[144];
    } data;
    uint8_t prev[32], hash[32];
};
_Static_assert(sizeof(struct record)==256, "MallDB v1");
struct entry {
    uint64_t seq, time;
    unsigned action, actor, node, target, result, operation;
};
extern struct account users[USERS];
extern struct station stations[STATIONS+1];
extern struct entry history[HISTORY];
extern uint64_t sequence;
extern unsigned journal_errors,commit_max;
extern unsigned interval, idle, lifetime, successes, failures;
bool database(void);
enum { RECORD_LIMIT=4096/sizeof(struct record) };
bool commit_records(struct record *rows,unsigned count);
bool commit(struct record *r);
bool audit_lookup(uint64_t seq, struct entry *out);
bool username(const char *s);
const char *description(unsigned action);
void activity_apply(const struct record *r);
unsigned activity_page(const struct body *q,struct body *b,unsigned user);
extern unsigned product_count;
bool inventory_init(void);
bool valid_stock(const struct record *r);
void stock_apply(const struct record *r);
unsigned stock_page(const struct body *q,struct body *b,unsigned user);
unsigned change_stock(const struct body *q,unsigned user,unsigned node,unsigned *id);
extern struct listing listings[MAX_PLACES+1];
bool directory_init(void);
bool valid_listing(const struct record *r);
unsigned directory_page(const struct body *q,struct body *page,unsigned user);
unsigned edit_listing(const struct body *q,unsigned user,unsigned node);
