#pragma once
#include "runtime.h"

struct update {
    unsigned number, station, timestamp;
    char text[96];
};
struct connection {
    unsigned node, role, shop, beats;
    bool secure, stale, busy, live;
    char name[32];
    const char *status, *notice;
    struct update feed[5];
};
extern struct connection client;
void client_start(unsigned node);
bool client_poll(void);
void client_activity(void);
void sign_in(const char *name, const char *password);
void sign_out(void);

#include "mall.h"
#include "proto.h"
struct preview_tile {
    unsigned desired, subscribed, frame_id, stamp;
    long received;
    uint8_t image[FRAME_BYTES];
};
struct interval_sample {
    unsigned number,time,mask;
    struct reading power[AREAS];
};
struct mall_cache {
    struct member members[MEMBER_LIMIT];
    unsigned members_count,watermark;
    struct body audit;
    bool extended,activity_full,loading_activity;
    unsigned products,movements,activities;
    struct product items[PRODUCT_LIMIT];
    struct movement moves[MOVEMENTS];
    struct activity activity[ACTIVITY_LIMIT];
    struct listing shops[MAX_PLACES+1];
    struct schedule timers[MAX_PLACES+1];
    struct interval_sample power, samples[ENERGY_SLOTS];
    bool enabled,ready,pending;
    unsigned presence,history_count,server_time;
    struct preview_tile tiles[TILES];
    struct state devices[MAX_PLACES+1],history[ARCHIVE];
    const char *notice;
};
extern struct mall_cache mall;
void send_change(struct body b);
void need_registry(bool open);
void read_audit(unsigned seq);
void need_activity(bool enabled);
void change_device(unsigned id,unsigned version,unsigned operation,unsigned value);
void watch_camera(unsigned slot,unsigned id);
void center_preferences(void);
void center_reset(void);
void center_draw(void);
bool center_orbit(long t,struct area *damage);
unsigned client_wait(void);
bool center_event(struct event e);
bool center_tick(long t);
