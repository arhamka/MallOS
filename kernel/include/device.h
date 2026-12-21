#pragma once
#include "cpu.h"
#include "abi.h"
enum kind { SERIAL, DISPLAY, KEYBOARD, MOUSE, BLOCK, NETWORK };
enum health { OFFLINE, ONLINE, FAILED };
struct device {
    const char *name;
    enum kind kind;
    enum health status;
    unsigned id, vector;
    u64 units, reads, writes, errors;
    bool (*init)(struct device *);
    void (*irq)(void);
    long (*read)(u64, void *, size_t);
    long (*write)(u64, void *, size_t);
    long (*control)(unsigned);
};
extern struct device *devices[16];
extern unsigned ndevices;
bool attach(struct device *d);
bool device_irq(unsigned vector);
long transfer(struct device *d, bool write, u64 unit, void *buf, size_t n);
void devices_init(void);
void isa_route(unsigned line, unsigned vector);
bool vmmouse_init(void);
int vmmouse_next(struct event *, unsigned, unsigned);
void ps2_init(unsigned w, unsigned h);
long input(struct frame *);
extern struct device disk;
void disk_init(void);
extern u64 keys, pointers, dropped;
extern unsigned input_peak;
void service_stats(bool detail);
extern u64 screen_width, screen_height, screen_bytes, updates;
