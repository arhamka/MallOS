#include "runtime.h"

static unsigned char bytes[24579], received[sizeof(bytes)];
static void send_all(long fd) {
    CHECK(call3(SOCK_SEND, fd, 0, 1) == BAD_ADDRESS);
    CHECK(call3(SOCK_SEND, fd, (long)bytes, 4097) == INVALID);
    for (unsigned i = 0; i < sizeof(bytes);) {
        unsigned left = sizeof(bytes)-i;
        long n = call3(SOCK_SEND, fd, (long)(bytes+i), left > 4096 ? 4096 : left);
        CHECK(n > 0 && n <= left);
        i += n;
    }
}
static void read_all(long fd) {
    CHECK(call3(SOCK_RECV, fd, 0x400000, 7) == BAD_ADDRESS);
    for (unsigned i = 0; i < sizeof(bytes);) {
        unsigned left = sizeof(bytes)-i;
        long n = call3(SOCK_RECV, fd, (long)(received+i), left > 317 ? 317 : left);
        CHECK(n > 0 && n <= left);
        i += n;
    }
    for (unsigned i = 0; i < sizeof(bytes); i++)
        CHECK(bytes[i] == received[i]);
}
void application(long id) {
    if (id == 99) {
        long own = call(SOCK_OPEN, 0, 0);
        CHECK(own > 1 && call(SOCK_CLOSE, 1, 0) == BAD_FD);
        return;
    }
    bool lan = id > 100;
    if (lan) {
        id -= 100;
        int file = open_file("/data/identity", F_CREATE | F_WRITE);
        CHECK(file == 0 && write_file(file, &id, sizeof(id)) == sizeof(id) && !close_file(file));
    }
    for (unsigned i = 0; i < sizeof(bytes); i++)
        bytes[i] = i*53 + i/23;
    long fd = call(SOCK_OPEN, 0, 0);
    CHECK(fd > 0 && call(SOCK_CLOSE, fd+90, 0) == BAD_FD);
    if (id == 1) {
        CHECK(!call(SOCK_BIND, fd, 8443) && !call(SOCK_LISTEN, fd, 8));
        CHECK(call(SOCK_ACCEPT, fd, 0) == AGAIN);
        CHECK(!call(SOCK_TIMEOUT, fd, 8));
        long start = now();
        CHECK(call(SOCK_ACCEPT, fd, 0) == TIMED_OUT && now()-start >= 8);
        CHECK(!call(SOCK_TIMEOUT, fd, 12000));
        PRINT("socket listener ready");
        long peers[3];
        int count = lan ? 3 : 1;
        for (int i = 0; i < count; i++) {
            peers[i] = call(SOCK_ACCEPT, fd, 0);
            CHECK(peers[i] > 0 && !call(SOCK_TIMEOUT, peers[i], 8000));
        }
        if (lan)
            PRINT("three simultaneous streams");
        for (int i = 0; i < count; i++) {
            fd = peers[i];
            read_all(fd);
            send_all(fd);
            if (i+1 < count) {
                CHECK(!call(SOCK_SHUTDOWN, fd, 0));
                CHECK(!call3(SOCK_RECV, fd, (long)received, 1));
                CHECK(!call(SOCK_CLOSE, fd, 0));
            }
        }
    } else {
        CHECK(call(SOCK_BIND, fd, 8443) == DENIED);
        CHECK(call3(SOCK_CONNECT, fd, 2, 8443) == INVALID);
        CHECK(!call(SOCK_TIMEOUT, fd, 4000));
        CHECK(!call3(SOCK_CONNECT, fd, 1, 8443));
        send_all(fd);
        read_all(fd);
    }
    CHECK(!call(SOCK_SHUTDOWN, fd, 0));
    CHECK(!call3(SOCK_RECV, fd, (long)bytes, 7));
    CHECK(!call(SOCK_CLOSE, fd, 0) && call(SOCK_CLOSE, fd, 0) == BAD_FD);
    for (int i = 0; i < 32 - (id == 1); i++)
        CHECK(call(SOCK_OPEN, 0, 0) > 0);
    CHECK(call(SOCK_OPEN, 0, 0) == TOO_MANY);
    PRINT("TCP user data and EOF verified");
}
