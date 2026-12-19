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
