#pragma once
#include "db.h"

struct session {
    unsigned user;
    uint8_t token[32];
    long created, active;
};
bool auth_init(void);
int authenticate(struct session *s, unsigned node, struct body *credentials);
int authorize(struct session *s, struct body *request);
bool invalidate(struct session *s, unsigned node, unsigned action);
bool expired(const struct session *s);
bool confirm(unsigned user, struct body *b, unsigned node);
