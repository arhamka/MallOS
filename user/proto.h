#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

enum message_type {
    HELLO=1, AUTH, HEARTBEAT, SUBSCRIBE, EVENT, SYNC_REQ, SYNC_RESP,
    COMMAND, RESULT, QUERY, RESPONSE, ACK, ERROR_MSG, DATA_PAGE
};
enum result {
    SUCCESS, BAD_FRAME, BAD_STATE, NO_AUTH, FORBIDDEN, UNSUPPORTED, REPEATED,
    LOGIN_FAILED, LOCKED, EXPIRED, UNENROLLED, CONFLICT, UNAVAILABLE
};
enum operation {
    LOGIN=1, LOGOUT, GET_STATUS, GET_AUDIT, SET_ACCOUNT, SET_ENROLLMENT,
    VIEW_MODULE, EDIT_MODULE, GET_PERMISSION, APPLY_VERIFIER,
    GET_PLAN=20, GET_DEVICES, GET_HISTORY, WATCH, SET_LOCK, ACK_FAULT, CLOSE_FAULT, SET_DEVICE, GET_ENERGY,
    SET_LIGHT, ANNOUNCE, SET_TIMER, GET_TIMERS, RESUME_TIMER, RUN_TIMER,
    GET_SHOPS, EDIT_SHOP,
    GET_PRODUCTS, GET_MOVES, CREATE_PRODUCT, EDIT_PRODUCT, ADD_STOCK, REMOVE_STOCK, ARCHIVE_PRODUCT, GET_ACTIVITY, GET_MEMBERS, EXPORT_FRAME,
    SNAPSHOT=1000, CAUGHT_UP, SESSION_END, USER_ACTIVE
};
enum { MEMBER_LIMIT=288 };
struct member {
    unsigned id,station,role,shop,enabled,last,status,user;
    char name[32];
};
_Static_assert(sizeof(struct member)==64,"sanitized registry entry");
struct header {
    uint32_t length;
    uint16_t version, type;
    uint64_t sequence, correlation;
};
struct body {
    uint32_t op, status, target, value;
    uint64_t after, timestamp;
    uint8_t session[32];
    union {
        struct { char name[32], secret[64], detail[96]; };
        uint8_t data[192];
    };
};
struct message {
    struct header h;
    struct body b;
};
_Static_assert(sizeof(struct header)==24 && sizeof(struct body)==256, "MallProto v1");
struct decoder {
    struct message m;
    unsigned have;
    uint64_t sequence;
};
unsigned payload_size(unsigned type);
bool encode(struct message *m, unsigned type, uint64_t sequence, uint64_t correlation);
int decode(struct decoder *d, const uint8_t *src, unsigned *len);
int allowed(unsigned type, bool identified, bool logged_in);
