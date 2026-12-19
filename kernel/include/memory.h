#pragma once
#include "cpu.h"
#define PAGE 4096ULL
struct limine_memmap_response;
void physical_init(const struct limine_memmap_response *map);
extern u64 total_pages, free_pages;
u64 frame_alloc(void);
bool frame_free(u64 p);
void *memset(void *dst, int value, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
