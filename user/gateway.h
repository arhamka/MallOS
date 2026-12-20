#pragma once
#include "db.h"
extern struct state devices[MAX_PLACES+1], archive[ARCHIVE];
extern unsigned archived, reports, rejected, frames, completed, failed_commands;
extern bool gateway_fault;
bool field_listener_enabled(void);
void field_start(void);
void field_poll(void);
bool state_valid(const struct record *);
void state_apply(const struct record *);
bool fresh(unsigned id);
const uint8_t *frame_bytes(unsigned id);
unsigned operate_device(unsigned id,unsigned op,unsigned value,uint64_t version,
                        unsigned user,unsigned station);
