#include "runtime.h"

static long wait_for(long child) {
    CHECK(child > 0);
    long status;
    while ((status = call(WAIT, child, 0)) == AGAIN)
        CHECK(!call(SLEEP, 2, 0));
    return status;
}

static void probe(void) {
    struct event e;
    CHECK(call(INPUT, 0, 0) == BAD_ADDRESS);
    PRINT("inject input");
    unsigned stage = 0;
    unsigned buttons = 0;
    while (stage < 4 || buttons != 15) {
        long n = call(INPUT, (long)&e, 0);
        if (n == AGAIN) {
            call(SLEEP, 1, 0);
            continue;
        }
        CHECK(n == sizeof(e));
        if (e.type == POINTER) {
            CHECK(e.x < 1280 && e.y < 720);
            if (e.x == 675 && e.y == 340)
                buttons |= 8 | e.buttons;
        }
        if (e.type == KEY) {
            if (stage == 0 && e.ch == 'A' && e.mods == SHIFT)
                stage++;
            else if (stage == 1 && e.code == 30 && !e.down)
                stage++;
            else if (stage == 2 && e.code == 203 && e.down)
                stage++;
            else if (stage == 3 && e.ch == 'x' && e.mods == (CTRL | ALT))
                stage++;
        }
    }
    PRINT("input verified");
}
static void large_storage(struct capacity cap) {
    static unsigned char bytes[12345], buf[12345];
    CHECK(cap.version == 2 && cap.block_size == 4096 && cap.inodes >= 16);
    CHECK(call(CAPACITY, 0, 0) == BAD_ADDRESS);
    for (unsigned i = 0; i < sizeof(bytes); i++)
        bytes[i] = i * 71 + i / 29;
    long fd = open_file("/data/records", F_WRITE | F_CREATE);
    CHECK(!fd);
    struct info m;
    CHECK(!stat_file(fd, &m));
    if (!m.size) {
        CHECK(write_file(fd, bytes, 4093) == 4093);
        CHECK(write_file(fd, bytes+4093, 4096) == 4096);
        CHECK(write_file(fd, bytes+8189, 4096) == 4096);
        CHECK(write_file(fd, bytes+12285, 60) == 60);
    } else {
        CHECK(m.size == sizeof(bytes) && read_file(fd, buf, 4096) == 4096);
        if (buf[4095] == bytes[4095]) {
            PRINT("persistent value one");
            CHECK(call(SEEK_FILE, fd, 4095) == 4095);
            CHECK(write_file(fd, "TX", 2) == 2);
        } else
            PRINT("persistent value two");
        memcpy(bytes + 4095, "TX", 2);
    }
    CHECK(call(SEEK_FILE, fd, sizeof(bytes)+1) == INVALID && !close_file(fd));
    CHECK(load_file("/data/records", buf, sizeof(buf)) == sizeof(buf));
    for (unsigned i = 0; i < sizeof(bytes); i++)
        CHECK(bytes[i] == buf[i]);
    if (cap.blocks == 16) {
        char path[] = "/data/a";
        for (unsigned i = 0; i < cap.inodes-1; i++) {
            path[6] = 'a'+i;
            CHECK(!open_file(path, F_WRITE|F_CREATE) && !close_file(0));
        }
        CHECK(open_file("/data/full", F_WRITE|F_CREATE) == FULL);
        CHECK(!open_file(path, F_WRITE));
        for (unsigned i = 0; i < cap.blocks-4; i++)
            CHECK(write_file(0, buf, 4096) == 4096);
        CHECK(write_file(0, buf, 1) == FULL && !close_file(0));
        CHECK(!call(CAPACITY, (long)&cap, 0) && !cap.free_blocks && !cap.free_inodes);
        for (unsigned i = 0; i < cap.inodes-1; i++) {
            path[6] = 'a'+i;
            CHECK(!erase(path));
        }
        CHECK(!call(CAPACITY, (long)&cap, 0) && cap.free_blocks == 12 && cap.free_inodes == 15);
        PRINT("MallFS exhaustion verified");
    } else {
        CHECK(load_file("/data/config/state", buf, sizeof(buf)) == 4);
        CHECK(buf[0] == 'b' && buf[1] == 'o' && buf[2] == 'o' && buf[3] == 't');
        PRINT("MallFS migration verified");
    }
    PRINT("MallFS verified");
}

static void storage(void) {
    struct capacity cap;
    if (!call(CAPACITY, (long)&cap, 0))
        return large_storage(cap);
    const char *path = "/data/state";
    long fd = call(OPEN, (long)path, F_WRITE);
    unsigned value = 0;
    if (fd == MISSING) {
        CHECK(call(OPEN, (long)path, F_WRITE | F_CREATE) == 0);
    } else {
        CHECK(fd == 0 && call3(READ, 0, (long)&value, 4) == 4);
        CHECK(value == 1 || value == 2);
        if (value == 1)
            PRINT("persistent value one");
        else
            PRINT("persistent value two");
        CHECK(!call(CLOSE, 0, 0) && call(OPEN, (long)path, F_WRITE) == 0);
    }
    value++;
    CHECK(call3(SAVE, 0, (long)&value, 4) == 4 && call(UNLINK, (long)path, 0) == BUSY);
    CHECK(!call(CLOSE, 0, 0));
    char tmp[] = "/data/temp";
    CHECK(call(OPEN, (long)tmp, F_WRITE | F_CREATE) == 0);
    CHECK(call3(SAVE, 0, 0x400000, 4096) == 4096 && call3(SAVE, 0, (long)&value, 1) == FULL);
    CHECK(!call(CLOSE, 0, 0) && !call(UNLINK, (long)tmp, 0) && call(OPEN, (long)tmp, 0) == MISSING);
    struct info m;
    const char *dir = "/data/config";
    if (value == 1) {
        CHECK(open_file(dir, F_WRITE | F_CREATE | F_DIRECTORY) == 0 && !close_file(0));
        CHECK(open_file("/data/config/state", F_WRITE | F_CREATE) == 0);
        CHECK(write_file(0, "boot", 4) == 4 && !close_file(0));
    }
    CHECK(erase(dir) == BUSY);
    CHECK(!open_file(dir, 0) && list(0, &m) == 1 && !strcmp(m.name, "state") && !close_file(0));
    char persisted[5] = {0};
    CHECK(load_file("/data/config/state", persisted, 4) == 4 && !strcmp(persisted, "boot"));
    char name[] = "/data/0";
    for (int i = 0; i < 5; i++) {
        name[6] = '0' + i;
        CHECK(!open_file(name, F_WRITE | F_CREATE) && !close_file(0));
    }
    CHECK(open_file("/data/overflow", F_WRITE | F_CREATE) == FULL);
    for (int i = 0; i < 5; i++) {
        name[6] = '0' + i;
        CHECK(!erase(name));
    }
    PRINT("MallFS verified");
}
void application(long test) {
    unsigned short cs;
    __asm__ volatile("mov %%cs,%0" : "=r"(cs));
    CHECK((cs & 3) == 3);
    PRINT("init entered ring 3");
    CHECK(open_file("/data/frame.ppm",0)==DENIED && erase("/data/frame.ppm")==DENIED);
    CHECK(open_file("/data/frame.ppm",F_CREATE|F_WRITE)==DENIED);
    CHECK(open_file("/data/core",0) == DENIED && erase("/data/core") == DENIED);
    CHECK(open_file("/data/core",F_CREATE|F_WRITE) == DENIED);
    CHECK(call(RUNTIME_STATS,0,0) == DENIED);
    CHECK(call(BOOTSTRAP, 0, 0) == DENIED);
    if (test)
        storage();
    struct info m;
    CHECK(call(OPEN, (long)"/boot/assets/station", 0) == 0);
    char title[40], raw[40];
    CHECK(config("/boot/assets/station", title, 1) == FULL);
    long length = config("/boot/assets/station", title, sizeof(title));
    CHECK(length > 0 && strlen(title) == (size_t)length);
    CHECK(print("runtime %s %u", "config", (unsigned)length) > 0);
    CHECK(print("%x") == INVALID);
    long count = read_file(0, raw, sizeof(raw));
    CHECK((count == length || (count == length + 1 && raw[length] == '\n')) && !close_file(0));
    raw[length] = 0;
    CHECK(!strcmp(title, raw));
    CHECK(call(OPEN, (long)"//", 0) == INVALID && call(OPEN, (long)"/../dev", 0) == INVALID);
    CHECK(call(OPEN, (long)"/absent", 0) == MISSING &&
          call(OPEN, (long)"/dev/kbd", F_WRITE) == DENIED);
    CHECK(call(OPEN, (long)"/dev", 0) == 0 && call(LIST, 0, (long)&m) == 1 && m.kind == REG);
    CHECK(call(CLOSE, 0, 0) == 0 && call(CLOSE, 0, 0) == BAD_FD);
    for (int i = 0; i < FD_LIMIT; i++)
        CHECK(call(OPEN, (long)"/dev/kbd", 0) == i);
    CHECK(call(OPEN, (long)"/dev", 0) == TOO_MANY);
    unsigned id;
    CHECK(call(STAT, 0, (long)&m) == 0 && m.size == 4);
    CHECK(call3(READ, 0, 0x400000, 4) == BAD_ADDRESS);
    CHECK(call3(READ, 0, (long)&id, 4) == 4 && id == 3 && !call3(READ, 0, (long)&id, 4));
    PRINT("VFS verified");
    CHECK(call(SPAWN, -1, 0) == INVALID && call(WAIT, 0, 0) == INVALID);
    long a = call(SPAWN, 1, 41), b = call(SPAWN, 1, 42);
    CHECK(a > 0 && b > a);
    long sleeper = call(SPAWN, 2, 4);
    CHECK(sleeper > 0 && !call(KILL, sleeper, 0) && wait_for(sleeper) == 9);
    for (int i = 0; i < 4; ++i)
        CHECK(wait_for(call(SPAWN, 2, i)) == 142);
    CHECK(wait_for(a) == 41 && wait_for(b) == 42);
    CHECK(call(WAIT, a, 0) == INVALID);
    CHECK(!call(CONNECT, 77, 1));
    volatile unsigned *page = (void *)call(SHARE, 0, 0);
    CHECK((long)page > 0 && !page[0]);
    page[0] = 777;
    CHECK(call(SEND, 0, 1) == BAD_ADDRESS && call(SEND, 0, 65) == INVALID);
    long peer = call(SPAWN, 3, 77);
    CHECK(peer > 0 && call(PIPE_PUSH, (long)"abc", 3) == 3);
    long start = now();
    for (unsigned i = 0; i < 1024; i++)
        CHECK(call(SEND, (long)&i, 4) == 4);
    CHECK(call(OBSERVE, 1, 0) == 1 && page[1] == 999);
    // Wait on an empty stream until the last writer exits.
    CHECK(!call(PIPE_PULL, (long)title, 1));
    CHECK(!wait_for(peer));
    CHECK(!call(PIPE_PULL, (long)title, 1) && call(SEND, (long)title, 1) == IO_ERROR);
    CHECK(print("IPC 1024 messages ticks=%u", (unsigned)(now() - start)) > 0);
    PRINT("init collected children");
    if (test)
        probe();
    stop(0);
}
