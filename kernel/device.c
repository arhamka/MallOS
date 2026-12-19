#include "device.h"
struct device *devices[16];
unsigned ndevices;

bool attach(struct device *d) {
    if (!d || !d->name || d->id || ndevices == 16 ||
        (d->vector && (!d->irq || d->vector < 33 || d->vector >= 128)))
        return false;
    for (unsigned i = 0; i < ndevices; i++)
        if (d->vector && devices[i]->vector == d->vector)
            return false;
    devices[ndevices++] = d;
    d->id = ndevices;
    d->status = (!d->init || d->init(d)) ? ONLINE : FAILED;
    log_start("DEVICE", d->name);
    serial_write(" id=");
    serial_number(d->id);
    serial_write(" status=");
    serial_number(d->status);
    serial_write("\n");
    return d->status == ONLINE;
}

bool device_irq(unsigned v) {
    for (unsigned i = 0; i < ndevices; i++) {
        struct device *d = devices[i];
        if (d->vector == v && v) {
            if (d->status == ONLINE)
                d->irq();
            return true;
        }
    }
    return false;
}

long transfer(struct device *d, bool write, u64 unit, void *buf, size_t n) {
    if (!d || !buf || !n || unit >= d->units)
        return INVALID;
    if (d->status != ONLINE)
        return IO_ERROR;
    long (*op)(u64, void *, size_t) = write ? d->write : d->read;
    if (!op)
        return DENIED;
    long result = op(unit, buf, n);
    if (result < 0) {
        if (result != AGAIN)
            d->errors++;
    } else if (write)
        d->writes++;
    else
        d->reads++;
    return result;
}

static long transmit(u64 offset, void *buf, size_t n) {
    (void)offset;
    char str[2] = {0};
    for (size_t i = 0; i < n; i++) {
        str[0] = ((char *)buf)[i];
        serial_write(str);
    }
    return n;
}
void devices_init(void) {
    static struct device uart = {.name = "com1", .kind = SERIAL, .units = 1, .write = transmit};
    static struct device fb = {.name = "fb0", .kind = DISPLAY, .units = 1};
    KASSERT(attach(&uart) && attach(&fb) && !attach(&uart) && !attach(NULL));
    char msg[] = "device write test\n";
    KASSERT(transfer(&uart, true, 0, msg, sizeof(msg) - 1) == sizeof(msg) - 1);
    KASSERT(transfer(&uart, false, 0, msg, 1) == DENIED &&
            transfer(&uart, true, 1, msg, 1) == INVALID);
    struct device absent = {.units = 1};
    KASSERT(transfer(&absent, true, 0, msg, 1) == IO_ERROR);
    log_start("PASS", "Device registry and IO guards\n");
}
