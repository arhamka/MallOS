#pragma once
#include "gateway.h"

enum { ENERGY_SLOTS=360 };
bool energy_open(void);
bool energy_flush(void);
void energy_reset(void);
bool energy_receive(unsigned id, unsigned watts, const uint8_t *payload, unsigned *level);
unsigned energy_query(const struct body *q, struct body *b);
extern struct reading live_power[AREAS];
