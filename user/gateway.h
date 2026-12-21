#pragma once
#include "db.h"
extern struct state devices[MAX_PLACES+1], archive[ARCHIVE];
extern unsigned archived, reports, rejected, frames, completed, failed_commands;
extern unsigned poll_max;
extern bool gateway_fault;
bool field_listener_enabled(void);
void field_start(void);
void field_poll(void);
bool state_valid(const struct record *);
void state_apply(const struct record *);
bool fresh(unsigned id);
const uint8_t *frame_bytes(unsigned id);
unsigned dispatch_device(unsigned id,unsigned op,unsigned value,uint64_t version,
                  unsigned user,unsigned station,unsigned edge);
extern struct schedule timers[MAX_PLACES+1];
extern unsigned running_timers,timer_runs,timer_errors;
bool valid_timer(const struct record *r);
void timer_apply(const struct record *r);
unsigned edit_timer(const struct body *q,unsigned user,unsigned node);
unsigned timer_page(const struct body *q,struct body *b);
void poll_timers(void);
void controller_failure(unsigned id);
