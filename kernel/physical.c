#include <limine.h>
#include "memory.h"

void *memset(void *dst, int value, size_t n) {
    for (size_t i = 0; i < n; ++i) ((u8 *)dst)[i] = value;
    return dst;
}
void *memcpy(void *dst, const void *src, size_t n) {
    for (size_t i = 0; i < n; ++i) ((u8 *)dst)[i] = ((const u8 *)src)[i];
    return dst;
}

#define WORDS (1U << 14) // First 4 GiB
static u64 allowed[WORDS], available[WORDS];
static unsigned cursor;
u64 total_pages, free_pages;

u64 frame_alloc(void) {
    u64 flags = irq_save(), p = 0;
    if (free_pages) {
        while (!available[cursor]) cursor = (cursor+1) % WORDS;
        unsigned bit = __builtin_ctzll(available[cursor]);
        available[cursor] &= ~(1ULL << bit);
        --free_pages;
        p = (cursor*64 + bit)*PAGE;
    }
    irq_restore(flags);
    return p;
}

bool frame_free(u64 p) {
    if (p % PAGE || p/PAGE >= WORDS*64) return false;
    u64 flags = irq_save(), bit = 1ULL << (p/PAGE % 64);
    unsigned i = p/PAGE/64;
    bool ok = (allowed[i] & bit) && !(available[i] & bit);
    if (ok) {
        available[i] |= bit;
        ++free_pages;
        cursor = i;
    }
    irq_restore(flags);
    return ok;
}

static void stress(void) {
    static u64 seen[WORDS];
    for (unsigned round = 0; round < 3; ++round) {
        for (u64 i = 0; i < total_pages; ++i) {
            u64 p = frame_alloc();
            KASSERT(p && !(p % PAGE));
            unsigned w = p/PAGE/64;
            u64 mask = 1ULL << (p/PAGE % 64);
            KASSERT((allowed[w] & mask) && !(seen[w] & mask));
            seen[w] |= mask;
        }
        KASSERT(!frame_alloc() && !free_pages && !frame_free(0) && !frame_free(UINT64_MAX-4095));
        for (unsigned w = 0; w < WORDS; ++w) {
            while (seen[w]) {
                u64 p = (w*64 + __builtin_ctzll(seen[w])) * PAGE;
                seen[w] &= seen[w]-1;
                KASSERT(!frame_free(p+1) && frame_free(p) && !frame_free(p));
            }
        }
        KASSERT(free_pages == total_pages);
    }
}

void physical_init(const struct limine_memmap_response *map) {
    // A reserved entry wins even if firmware ranges overlap partially.
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (u64 i = 0; i < map->entry_count; ++i) {
            const struct limine_memmap_entry *e = map->entries[i];
            if (!e->length || (e->type == LIMINE_MEMMAP_USABLE) != (pass == 0)) continue;
            u64 first = e->base/PAGE, end = e->base + e->length;
            if (!pass && e->base%PAGE) first++;
            u64 limit = end/PAGE + (pass && end%PAGE);
            for (u64 j = first; j < limit && j < WORDS*64; ++j) {
                u64 mask = 1ULL << (j%64);
                if (pass) allowed[j/64] &= ~mask;
                else allowed[j/64] |= mask;
            }
        }
    }
    allowed[0] &= ~1ULL;
    for (unsigned i = 0; i < WORDS; ++i) {
        available[i] = allowed[i];
        total_pages += __builtin_popcountll(allowed[i]);
    }
    free_pages = total_pages;
    KASSERT(total_pages && !frame_free(root()));
    stress();
    log_start("PASS", "Frame exhaustion and reuse\n");
}
