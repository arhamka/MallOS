#include "memory.h"

#define BORROWED 512
#define PTE_PRESENT 1
#define HUGE 128
#define NX (1ULL << 63)
#define ADDRESS 0x000ffffffffff000ULL
u64 kernel_root;

static u64 *table(u64 p) {
    return (void *)(hhdm + (p & ADDRESS));
}
static u64 fresh(void) {
    u64 p = frame_alloc();
    if (p)
        memset(table(p), 0, PAGE);
    return p;
}

u64 space_new(void) {
    u64 p = fresh();
    if (p)
        memcpy(table(p) + 256, table(kernel_root) + 256, PAGE / 2);
    return p;
}

static void release(u64 p, unsigned depth, unsigned count) {
    if (depth) {
        for (unsigned i = 0; i < count; ++i) {
            u64 e = table(p)[i];
            if ((e & PTE_PRESENT) && !(e & BORROWED))
                release(e & ADDRESS, depth - 1, 512);
        }
    }
    KASSERT(frame_free(p));
}

void space_drop(u64 p) {
    KASSERT(p && p != root() && p != kernel_root);
    release(p, 4, 256);
}

u64 translate(u64 p, u64 va, unsigned need) {
    if (!p || (va >= UEND && va < 0xffff800000000000ULL))
        return 0;
    for (int shift = 39; shift >= 12; shift -= 9) {
        u64 e = table(p)[(va >> shift) & 511];
        unsigned required = PTE_PRESENT | (need & (USER | WRITE));
        if ((e & required) != required || ((need & EXEC) && (e & NX)))
            return 0;
        p = e & ADDRESS;
        if (shift == 12 || (e & HUGE)) {
            u64 mask = (1ULL << shift) - 1;
            return (p & ~mask) | (va & mask);
        }
    }
    return 0;
}

// Every non-borrowed leaf in the managed regions owns a unique frame. Keep the shared
// kernel PDPT pinned so edits are visible through all existing roots.
static bool edit(u64 p, u64 va, unsigned perm, bool add, u64 shared) {
    bool user = va >= PAGE && va < UEND;
    if (!p || va % PAGE ||
        (user ? p == kernel_root : (p != kernel_root || va < KBASE || va >= KBASE + (1ULL << 39))))
        return false;
    if (add && (user != !!(perm & USER) || (perm & ~(USER | WRITE | EXEC)) ||
                ((!user || (perm & WRITE)) && (perm & EXEC))))
        return false;
    u64 *path[4];
    int level = 0;
    bool success = false;
    for (; level < 4; ++level) {
        u64 *slot = path[level] = &table(p)[(va >> (39 - level * 9)) & 511];
        if (level == 3) {
            if (add) {
                if (*slot || !(p = shared ? shared | BORROWED : fresh()))
                    break;
                *slot = p | PTE_PRESENT | (perm & (WRITE | USER)) | (perm & EXEC ? 0 : NX);
            } else {
                if (!*slot || (*slot & BORROWED))
                    break;
                p = *slot & ADDRESS;
                *slot = 0;
            }
            __asm__ volatile("invlpg (%0)" ::"r"(va) : "memory");
            if (add)
                return true;
            KASSERT(frame_free(p));
            success = true;
            break;
        }
        if (!*slot) {
            if (!add || !(p = fresh()))
                break;
            *slot = p | PTE_PRESENT | WRITE | (perm & USER);
        }
        p = *slot & ADDRESS;
    }
    // Also undo partially built paths on allocation failure.
    while (level > (user ? 0 : 1)) {
        u64 *slot = path[--level];
        for (int i = 0; i < 512; ++i)
            if (table(*slot)[i])
                return success;
        KASSERT(frame_free(*slot & ADDRESS));
        *slot = 0;
    }
    return success;
}

static bool update(u64 p, u64 va, unsigned perm, bool add) {
    u64 flags = irq_save();
    bool result = edit(p, va, perm, add, 0);
    irq_restore(flags);
    return result;
}
bool page_new(u64 p, u64 va, unsigned perm) {
    return update(p, va, perm, true);
}
bool page_drop(u64 p, u64 va) {
    return update(p, va, 0, false);
}

extern void probe_write(u64), probe_return(void);
static u64 expected;
bool fault_probe(struct frame *f) {
    if (!expected || f->rip != (u64)probe_write || f->cs != 8)
        return false;
    u64 va;
    __asm__ volatile("mov %%cr2,%0" : "=r"(va));
    KASSERT(va == KBASE && f->error == expected);
    expected = 0;
    f->rip = (u64)probe_return;
    return true;
}

void vm_init(void) {
    u64 cr0;
    __asm__ volatile("mov %%cr0,%0" : "=r"(cr0));
    __asm__ volatile("mov %0,%%cr0" ::"r"(cr0 | (1UL << 16)) : "memory");
    u32 efer;
    __asm__ volatile("rdmsr" : "=a"(efer) : "c"(0xc0000080) : "rdx");
    KASSERT(efer & (1 << 11));
    kernel_root = root();
    kernel_root = space_new();
    KASSERT(kernel_root && !table(kernel_root)[509]);
    u64 shared = fresh();
    KASSERT(shared);
    table(kernel_root)[509] = shared | PTE_PRESENT | WRITE | NX;
    activate(kernel_root);
    u64 before = free_pages;
    KASSERT(!page_new(root(), KBASE, USER) && !page_new(root(), KBASE + 1, WRITE));
    KASSERT(!page_new(root(), KBASE, EXEC));
    // Leave enough frames for both tables but none for the data page.
    // Chain the held frames through their direct-map aliases.
    u64 head = 0;
    while (free_pages > 2) {
        u64 page = frame_alloc();
        KASSERT(page);
        *table(page) = head;
        head = page;
    }
    KASSERT(!page_new(root(), KBASE, WRITE) && free_pages == 2);
    while (head) {
        u64 page = head;
        head = *table(head);
        KASSERT(frame_free(page));
    }
    KASSERT(free_pages == before);
    KASSERT(page_new(root(), KBASE, WRITE) && !page_new(root(), KBASE, WRITE));
    *(volatile u64 *)KBASE = 123;
    u64 p = translate(root(), KBASE, WRITE);
    KASSERT(p && *table(p) == 123 && translate(root(), KBASE + 3, 0) == p + 3);
    KASSERT(!translate(root(), KBASE, EXEC) && !translate(root(), KBASE, USER));
    KASSERT(page_drop(root(), KBASE) && !page_drop(root(), KBASE));
    expected = 2;
    probe_write(KBASE);
    KASSERT(!expected && page_new(root(), KBASE, 0));
    expected = 3;
    probe_write(KBASE);
    KASSERT(!expected && page_drop(root(), KBASE) && free_pages == before);
    log_start("PASS", "Paging and controlled page faults\n");
}

// Channel owns the frame. Process teardown drops only its page tables.
bool page_share(u64 p, u64 va, u64 physical) {
    return physical && !(physical % PAGE) && edit(p, va, USER | WRITE, true, physical);
}
