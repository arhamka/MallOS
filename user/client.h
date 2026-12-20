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
void sign_in(const char *name, const char *password);
void sign_out(void);

#include "mall.h"
#include "proto.h"
struct preview_tile {
    unsigned desired, subscribed, frame_id, stamp;
    long received;
    uint8_t image[FRAME_BYTES];
};
struct mall_cache {
    bool enabled,ready,pending;
    unsigned presence,history_count,server_time;
    struct preview_tile tiles[TILES];
    struct state devices[MAX_PLACES+1],history[ARCHIVE];
    const char *notice;
};
extern struct mall_cache mall;
void change_device(unsigned id,unsigned version,unsigned operation,unsigned value);
void watch_camera(unsigned slot,unsigned id);
void center_reset(void);
void center_draw(void);
bool center_event(struct event e);
