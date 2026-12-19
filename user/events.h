#pragma once
#include "db.h"
struct body event_data(const struct entry *e);
bool next_event_after(struct body *out, uint64_t *cursor, unsigned node, unsigned user, bool global);
