#pragma once
enum call {
    PID,
    TID,
    OUTPUT,
    YIELD,
    SLEEP,
    EXIT,
    GROW,
    THREAD,
    THREAD_EXIT,
    CLOCK,
    SPAWN,
    WAIT,
    KILL,
    INPUT,
    OPEN,
    CLOSE,
    READ,
    SAVE,
    LIST,
    STAT,
    UNLINK,
    CONNECT,
    SEND,
    RECEIVE,
    PIPE_PUSH,
    PIPE_PULL,
    SHARE,
    SIGNAL,
    OBSERVE,
    SCREEN,
    PRESENT,
    CAPACITY,
    SEEK_FILE,
    SOCK_OPEN,
    SOCK_BIND,
    SOCK_LISTEN,
    SOCK_ACCEPT,
    SOCK_CONNECT,
    SOCK_SEND,
    SOCK_RECV,
    SOCK_SHUTDOWN,
    SOCK_CLOSE,
    SOCK_TIMEOUT,
    SEED,
    WALL_TIME,
    NODE_CONFIG,
    BOOTSTRAP,
    TEST_INPUT,
    RUNTIME_STATS,
    MALL_CONFIG,
    DEVICE_KEY,
    DISPLAY_PROFILE
};
struct runtime_stats {
    unsigned long rx, tx, errors, free_pages, heap, switches, uptime;
    unsigned char mac[6], online, ip, devices, processes, threads, ready;
    unsigned char queue[4];
};
struct capacity {
    unsigned version, inodes, free_inodes, blocks, free_blocks, block_size;
};
enum error {
    TIMED_OUT = -110,
    IO_ERROR = -5,
    DENIED = -1,
    AGAIN = -11,
    NO_MEMORY = -12,
    BAD_ADDRESS = -14,
    INVALID = -22,
    UNKNOWN = -38
};
enum { SHIFT = 1, CTRL = 2, ALT = 4, CAPS = 8, KEY = 1, POINTER = 2 };
enum { WHEEL_UP=1, WHEEL_DOWN=2 };
struct event {
    unsigned type, code, down, mods, ch, x, y, buttons;
};
enum {
    DIR = 1,
    REG = 2,
    F_WRITE = 1,
    F_CREATE = 2,
    F_DIRECTORY = 4,
    FD_LIMIT = 8,
    PATH_LIMIT = 96,
    MISSING = -2,
    BAD_FD = -9,
    BUSY = -16,
    NOT_DIR = -20,
    TOO_MANY = -24,
    FULL = -28
};
struct info {
    char name[32];
    unsigned kind, mode, uid, size;
};
struct area {
    int x, y, w, h;
};
