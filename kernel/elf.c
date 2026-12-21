#include "device.h"
#include "vfs.h"
#include "task.h"
#include "abi.h"

struct header {
    u8 ident[16];
    u16 type, machine;
    u32 version;
    u64 entry, phoff, shoff;
    u32 flags;
    u16 size, phsize, count, shsize, sections, names;
};
struct segment {
    u32 type, flags;
    u64 offset, va, pa, filesz, memsz, align;
};
_Static_assert(sizeof(struct header) == 64 && sizeof(struct segment) == 56, "ELF64");

static const char *images[] = {"/boot/bin/init.elf", "/boot/bin/worker.elf", "/boot/bin/fault.elf",
                               "/boot/bin/peer.elf", "/boot/bin/draw.elf",   "/boot/bin/shell.elf",
                               "/boot/bin/socketprobe.elf", "/boot/bin/cryptoprobe.elf",
                               "/boot/bin/tlsprobe.elf", "/boot/bin/core.elf",
                               "/boot/bin/check.elf"};

static bool valid(const struct segment *s, size_t n) {
    return s->type == 1 && s->align == PAGE && !(s->va % PAGE) && !(s->offset % PAGE) &&
           s->va >= 0x400000 && s->va < 0x800000 && s->memsz && s->memsz <= 0x800000 - s->va &&
           s->filesz <= s->memsz && s->offset <= n && s->filesz <= n - s->offset &&
           (s->flags == 4 || s->flags == 5 || s->flags == 6);
}

// The caller discards the whole unpublished address space on any error.
static long load(struct process *p, const u8 *file, size_t n, u64 arg) {
    struct header h;
    if (n < sizeof(h))
        return INVALID;
    memcpy(&h, file, sizeof(h));
    static const u8 ident[] = {127, 'E', 'L', 'F', 2, 1, 1};
    for (unsigned i = 0; i < sizeof(ident); ++i)
        if (h.ident[i] != ident[i])
            return INVALID;
    if (h.type != 2 || h.machine != 62 || h.version != 1 || h.size != sizeof(h) ||
        h.phsize != sizeof(struct segment) || !h.count || h.count > 8 || h.phoff < sizeof(h) ||
        h.phoff > n || h.count * h.phsize > n - h.phoff)
        return INVALID;
    bool executable = false;
    for (unsigned i = 0; i < h.count; ++i) {
        struct segment s;
        memcpy(&s, file + h.phoff + i * h.phsize, sizeof(s));
        if (!valid(&s, n))
            return INVALID;
        if (s.flags == 5 && h.entry >= s.va && h.entry - s.va < s.filesz)
            executable = true;
        unsigned perm = USER | (s.flags == 5 ? EXEC : s.flags == 6 ? WRITE : 0);
        for (u64 j = 0; j < s.memsz; j += PAGE) {
            if (translate(p->space, s.va + j, 0))
                return INVALID;
            if (!page_new(p->space, s.va + j, perm))
                return NO_MEMORY;
            if (j < s.filesz) {
                u64 phys = translate(p->space, s.va + j, USER);
                size_t bytes = s.filesz - j;
                memcpy((void *)(hhdm + phys), file + s.offset + j, bytes < PAGE ? bytes : PAGE);
            }
        }
    }
    if (!executable)
        return INVALID;
    return user_thread(p, h.entry, arg) ? (long)p->pid : AGAIN;
}

long spawn(struct process *parent, u64 index, u64 arg) {
    if (index >= sizeof(images) / sizeof(images[0]) || (parent && (!index || index > 3)))
        return INVALID;
    struct node *file;
    if (resolve(images[index], &file) || file->meta.kind != REG || !(file->meta.mode & 1))
        return MISSING;
    u64 caps = 0;
    switch (index) {
    case 0:
        caps = CAP_SPAWN | CAP_IPC | CAP_FILES | (probe_mode ? CAP_INPUT : 0);
        break;
    case 3:
        caps = CAP_IPC;
        break;
    case 4:
        caps = CAP_VIDEO;
        break;
    case 9:
        caps = CAP_PRIVATE | CAP_NET | CAP_LISTEN | CAP_FILES | CAP_SERVER | CAP_VIDEO;
        break;
    case 10:
        caps = CAP_PRIVATE | CAP_NET | CAP_TEST;
        break;
    case 8:
        caps = CAP_PRIVATE | CAP_NET | (arg == 1 ? CAP_LISTEN : 0);
        break;
    case 7:
        caps = CAP_PRIVATE;
        break;
    case 6:
        caps = CAP_NET | (arg == 1 || arg == 101 ? CAP_LISTEN : 0) | (arg > 100 ? CAP_FILES : 0);
        break;
    case 5:
        caps = CAP_VIDEO | CAP_INPUT | CAP_DISPLAY_PREFS | (arg ? CAP_NET | CAP_PRIVATE : 0);
        break;
    }
    struct process *p = process_new(parent, CAP_OUTPUT | caps);
    if (!p)
        return AGAIN;
    p->application = images[index];
    long result = load(p, file->data, file->meta.size, arg);
    if (result < 0) {
        int status;
        terminate(p, 1);
        KASSERT(collect(p->parent, p->pid, &status));
    }
    return result;
}

void program_test(void) {
    u64 before = free_pages, used = heap_used, faults = vectors[14];
    struct process *test = process_new(NULL, 0);
    struct node *file;
    KASSERT(!resolve(images[0], &file) && file->meta.size >= 128);
    const u8 *init_start = file->data;
    KASSERT(test && load(test, init_start, 63, 0) == INVALID);
    KASSERT(load(test, init_start, 128, 0) == INVALID);
    struct segment bad = {.type = 1, .flags = 7, .align = PAGE, .va = 0x400000, .memsz = 1};
    KASSERT(!valid(&bad, PAGE));
    bad.flags = 5;
    bad.offset = UINT64_MAX - PAGE + 1;
    KASSERT(!valid(&bad, PAGE));
    terminate(test, 0);
    int status;
    KASSERT(collect(0, test->pid, &status));
    long pid = spawn(NULL, 0, probe_mode);
    KASSERT(pid > 0);
    diagnostics();
    service_stats(false);
    sleep_ticks(8);
    diagnostics();
    service_stats(false);
    while (!collect(0, pid, &status))
        sleep_ticks(4);
    log_start("INFO", "init status=");
    serial_number(status);
    serial_write("\n");
    ipc_check();
    KASSERT(!status && vectors[14] == faults + 4);
    KASSERT(before == free_pages && used == heap_used);
    log_start("PASS", "ELF workers isolation and fault containment\n");
}
