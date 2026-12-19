#pragma once
#include "proto.h"
#include "tls.h"
struct wire {
    struct tls tls;
    struct decoder decoder;
    uint64_t sequence;
    uint8_t input[1024], output[4096];
    unsigned first, end, queued;
};
bool enqueue(struct wire *w, unsigned type, uint64_t correlation, struct body body);
bool pump(struct wire *w);
int receive(struct wire *w);
void drop(struct wire *w);
