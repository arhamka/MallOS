#pragma once

#include <stdint.h>

struct limine_framebuffer;

void serial_init(void);
void serial_write(const char *text);
void serial_number(uint64_t value);
void serial_hex(uint64_t value);
void log_start(const char *level, const char *text);

void display_init(const struct limine_framebuffer *fb);
void display_boot(const char *role, uint64_t usable_mib);
void display_stage(const char *message, uint64_t tick);
void display_panic(const char *reason);

_Noreturn void panic(const char *reason);
#define KASSERT(condition) do { if (!(condition)) panic(#condition); } while (0)
