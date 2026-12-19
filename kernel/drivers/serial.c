#include "console.h"

enum { COM1 = 0x3f8 };
static uint64_t start_ticks;

static inline void out8(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port));
}

static inline uint8_t in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void serial_init(void) {
    start_ticks = __builtin_readcyclecounter();
    out8(COM1 + 1, 0);       // Disable UART interrupts.
    out8(COM1 + 3, 0x80);    // Set divisor to 1 for 115200 baud.
    out8(COM1, 1);
    out8(COM1 + 1, 0);
    out8(COM1 + 3, 3);       // 8 data bits, no parity, 1 stop bit.
    out8(COM1 + 2, 0x07);
    out8(COM1 + 4, 0x03);
}

static void put_char(char ch) {
    // A missing or stuck UART must not prevent framebuffer diagnostics.
    for (unsigned i = 0; i < 10000; ++i) {
        if (in8(COM1 + 5) & 0x20) {
            out8(COM1, ch);
            return;
        }
    }
}

void serial_write(const char *text) {
    while (*text) {
        if (*text == '\n') put_char('\r');
        put_char(*text++);
    }
}

static void write_digits(uint64_t value, unsigned base) {
    char buf[20];
    unsigned count = 0;
    do {
        buf[count++] = "0123456789abcdef"[value % base];
        value /= base;
    } while (value);
    while (count) put_char(buf[--count]);
}

void serial_number(uint64_t value) {
    write_digits(value, 10);
}

void serial_hex(uint64_t value) {
    serial_write("0x");
    write_digits(value, 16);
}

void log_start(const char *level, const char *text) {
    serial_write("[+");
    serial_number(__builtin_readcyclecounter() - start_ticks);
    serial_write(" tsc] ");
    serial_write(level);
    serial_write(" ");
    serial_write(text);
}
