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

#define KBASE 0xfffffe8000000000ULL
#define UEND (1ULL << 47)
enum { WRITE = 2, USER = 4, EXEC = 8 };
extern u64 kernel_root;
void vm_init(void);
u64 space_new(void);
void space_drop(u64 space);
bool page_new(u64 space, u64 va, unsigned perm);
bool page_drop(u64 space, u64 va);
u64 translate(u64 space, u64 va, unsigned need);
bool fault_probe(struct frame *f);

void heap_init(void);
extern size_t heap_used;
void *kmalloc(size_t n);
bool kfree(void *ptr);
bool page_share(u64 root, u64 va, u64 physical);
