#pragma once
#include <stdint.h>
#include <stdbool.h>
enum kind_id { MALL=1, FLOOR, ZONE, SHOP, CAMERA, DOOR, METER, LIGHT, SPEAKER };
enum { BASE_PLACES=115, AREAS=8, EXTENDED_PLACES=BASE_PLACES+3*AREAS };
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
extern bool sealed, extended;
bool valid_place(const struct place *p, const struct place *previous, unsigned count);
bool has_unit(unsigned unit);
bool migrate(void);

struct reading {
    uint64_t total, delta; // watt milliseconds
    uint32_t watts, peak;
};
_Static_assert(sizeof(struct reading)==24,"power sample");
enum health_id { UNKNOWN_LINK, FRESH, LATE, DISCONNECTED };
enum door_bits { OPENED=1, LOCKED_BIT=2, FORCED=4, HELD=8 };
enum problem { SIGNAL_LOSS=1, FORCED_OPEN=2, HELD_OPEN=4, UNREACHABLE=8, HIGH_LOAD=16, EXCESS_LOAD=32, BAD_READING=64, COMMAND_FAULT=128 };
enum workflow { CLEAR, RAISED, ASSIGNED, RESOLVED };
enum outcome { NONE, PENDING, CONFIRMED, REJECTED, UNCERTAIN };
enum { FRAME_BYTES=192, ARCHIVE=64, TILES=4 };
struct state {
    unsigned version, reported, incident, created, updated, request;
    uint16_t device, operator_id, closer, requester, station;
    uint8_t health, bits, cause, active, stage, command, outcome;
    uint8_t suspended, automatic, failure;
};
_Static_assert(sizeof(struct state)==44,"device snapshot");
static inline const char *fault_name(unsigned cause) {
    return cause&BAD_READING ? "Invalid reading" : cause&EXCESS_LOAD ? "Abnormal load" :
           cause&HIGH_LOAD ? "High load" : cause&COMMAND_FAULT ? "Command failed" :
           cause&FORCED_OPEN ? "Forced open" : cause&SIGNAL_LOSS ? "Signal lost" :
           cause&HELD_OPEN ? "Held open" : cause&UNREACHABLE ? "Controller offline" : "Normal";
}

struct schedule {
    unsigned device,start,end,level,days,enabled,actor,version,last,next,result,manual;
};
_Static_assert(sizeof(struct schedule)==48,"lighting schedule");
static inline const char *announcement(unsigned number) {
    const char *const messages[]={"Idle","Welcome to Tideway Arcade","Closing in 30 minutes",
        "Customer service is on Ground","Visit the seasonal market","Enjoy the food court"};
    return number<=5 ? messages[number]:"Unknown";
}

struct listing {
    unsigned id,version,open,from,until,tenant;
    char contact[40];
};
_Static_assert(sizeof(struct listing)==64,"directory entry");

enum { UNIT_COUNT=30, PRODUCT_LIMIT=64, MOVEMENTS=64, MAX_STOCK=1000000, MAX_PRICE=99999999 };
enum inventory_status { AVAILABLE, LOW, EMPTY, RETIRED };
struct product {
    unsigned id,shop,version,created,modified,category,price,stock,threshold,status,creator,editor;
    char sku[16],name[32];
};
struct movement {
    unsigned id,version,time,actor,before,after,action,status;
};
_Static_assert(sizeof(struct product)==96 && sizeof(struct movement)==32,"inventory pages");
static inline unsigned stock_state(unsigned stock,unsigned threshold) {
    return !stock ? EMPTY:stock<=threshold ? LOW:AVAILABLE;
}
static inline bool valid_product(const struct product *p) {
    if (!p->category || p->category>5 || p->stock>MAX_STOCK || p->threshold>MAX_STOCK ||
        !p->price || p->price>MAX_PRICE || !p->name[0] || p->name[0]==' ' || p->name[31] ||
        !p->sku[0] || p->sku[15]) return false;
    for (const char *s=p->name;*s;s++)
        if (*s<32 || *s>126 || (*s==' ' && !s[1])) return false;
    for (const char *s=p->sku;*s;s++)
        if (!((*s>='A' && *s<='Z') || (*s>='0' && *s<='9') ||
            (s!=p->sku && *s=='-' && s[1]))) return false;
    return true;
}


enum { ACTIVITY_LIMIT=256, ENERGY_SLOTS=360 };
struct activity {
    unsigned seq,time,incident,request;
    uint16_t device,actor,node;
    uint8_t action,health,bits,cause,stage,command,outcome,automatic,suspended,active;
};
_Static_assert(sizeof(struct activity)==32,"activity page");

enum { ALERT_NONE, ALERT_LOW, ALERT_EMPTY, ALERT_CLEARED };
