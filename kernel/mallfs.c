#include "vfs.h"
#include "device.h"

// One allocation bit owns an inode and its corresponding 4 KiB block.
// Serialize on the single CPU under syscall IRQ exclusion.
#define MAGIC 0x53464c4d
#define COMMIT 0x31474f4c
struct super {
    u32 magic, version, map, seq;
    struct info inode[8];
    u32 hashes[8], parent[8], reserved[11], check;
};
struct record {
    u32 magic, index, seq, reserved[124], check;
};
_Static_assert(sizeof(struct super) == 512 && sizeof(struct record) == 512, "MallFS disk layout");
static struct super live, next;
static u8 cache[8][4096], pending[4096];
static bool writable, cut;
static const struct filesystem mall;

static u32 hash(const void *data, unsigned n) {
    const u8 *b = data;
    u32 h = 2166136261u;
    while (n--)
        h = (h ^ *b++) * 16777619u;
    return h;
}
static bool valid(const struct super *s) {
    if (s->magic != MAGIC || s->version != 1 || s->map > 255 || s->check != hash(s, 508))
        return false;
    for (unsigned i = 0; i < 8; i++)
        if (s->map & (1u << i)) {
            const struct info *m = s->inode + i;
            if ((m->kind != REG && m->kind != DIR) || m->uid != 1000 ||
                (m->kind == DIR ? (m->mode != 0700 || m->size)
                                : (m->mode != 0600 || m->size > 4096)) ||
                m->name[31] || !m->name[0] || same(m->name, ".") || same(m->name, ".."))
                return false;
            for (const char *p = m->name; *p; p++)
                if (*p <= 32 || *p == '/')
                    return false;
            unsigned parent = s->parent[i];
            for (unsigned depth = 0; parent; depth++) {
                if (depth >= 8 || parent > 8)
                    return false;
                unsigned j = parent - 1;
                if (!(s->map & (1u << j)) || s->inode[j].kind != DIR)
                    return false;
                parent = s->parent[j];
            }
            for (unsigned j = 0; j < i; j++)
                if ((s->map & (1u << j)) && s->parent[i] == s->parent[j] &&
                    same(m->name, s->inode[j].name))
                    return false;
        }
    return true;
}
static bool io(bool write, unsigned lba, void *buf, unsigned count) {
    for (unsigned i = 0; i < count; i++)
        if (transfer(&disk, write, lba + i, (u8 *)buf + i * 512, 512) != 512)
            return false;
    return true;
}
static bool sync(void) {
    return !disk.control(0);
}
static bool apply(unsigned i) {
    struct record clear = {0};
    if (!io(true, 16 + i * 8, pending, 8) || !io(true, 0, &next, 1) || !sync() ||
        !io(true, 1, &clear, 1) || !sync())
        return false;
    live = next;
    memcpy(cache[i], pending, 4096);
    return true;
}
static bool commit(unsigned i) {
    if (!writable)
        return false;
    writable = false; // Fail closed on uncertain write or flush.
    next.seq++;
    next.hashes[i] = hash(pending, 4096);
    next.check = hash(&next, 508);
    struct record r = {.magic = COMMIT, .index = i, .seq = next.seq};
    r.check = hash(&r, 508);
    if (!valid(&next) || !io(true, 2, &next, 1) || !io(true, 3, pending, 8) || !sync() ||
        !io(true, 1, &r, 1) || !sync())
        return false;
    if (cut) {
        log_start("TEST", "Durable MallFS commit before home write\n");
        for (;;)
            __asm__ volatile("hlt");
    }
    writable = apply(i);
    return writable;
}
static long change(struct node *n, unsigned pos, const void *buf, unsigned len) {
    if (pos > 4096 || len > 4096 - pos)
        return FULL;
    unsigned i = n->index;
    next = live;
    memcpy(pending, cache[i], 4096);
    memcpy(pending + pos, buf, len);
    if (pos + len > n->meta.size)
        next.inode[i].size = pos + len;
    if (!commit(i))
        return IO_ERROR;
    n->meta = live.inode[i];
    return len;
}
static long create(struct node *parent, const char *name, struct node **out, unsigned kind) {
    unsigned i = 0;
    while (i < 8 && live.map & (1u << i))
        i++;
    if (i == 8)
        return FULL;
    next = live;
    next.map |= 1u << i;
    next.parent[i] = parent->parent == nodes ? 0 : parent->index + 1;
    struct info *m = &next.inode[i];
    *m = (struct info){.kind = kind, .mode = kind == DIR ? 0700 : 0600, .uid = 1000};
    for (unsigned j = 0; name[j]; j++)
        m->name[j] = name[j];
    struct node *n = publish(parent, *m, cache[i]);
    if (!n)
        return FULL;
    memset(pending, 0, 4096);
    if (!commit(i)) {
        memset(n, 0, sizeof(*n));
        return IO_ERROR;
    }
    n->index = i;
    *out = n;
    return 0;
}
static long remove_file(struct node *n) {
    unsigned i = n->index;
    next = live;
    next.parent[i] = 0;
    next.map &= ~(1u << i);
    memset(&next.inode[i], 0, sizeof(struct info));
    memset(pending, 0, 4096);
    if (!commit(i))
        return IO_ERROR;
    memset(n, 0, sizeof(*n));
    return 0;
}
static const struct filesystem mall = {"mallfs", change, create, remove_file, NULL};
static bool load_disk(void) {
    struct record r;
    if (disk.units != 8192 || !io(false, 1, &r, 1))
        return false;
    if (r.magic) {
        if (r.magic != COMMIT || r.check != hash(&r, 508) || r.index >= 8 ||
            !io(false, 2, &next, 1) || !valid(&next) || r.seq != next.seq ||
            !io(false, 3, pending, 8) || hash(pending, 4096) != next.hashes[r.index] ||
            !apply(r.index))
            return false;
        log_start("PASS", "MallFS replay\n");
    } else {
        for (int i = 0; i < 512; i++)
            if (((u8 *)&r)[i])
                return false;
    }
    if (!io(false, 0, &live, 1) || !valid(&live))
        return false;
    for (unsigned i = 0; i < 8; i++)
        if (live.map & (1u << i)) {
            if (!io(false, 16 + i * 8, cache[i], 8) || hash(cache[i], 4096) != live.hashes[i])
                return false;
        }
    return true;
}
void mallfs_init(void) {
    if (disk.status != ONLINE)
        return;
    if (disk.units != 8192) {
        if (!mount_v2())
            log_start("WARN", "MallFS rejected\n");
        return;
    }
    if (!load_disk()) {
        log_start("WARN", "MallFS rejected\n");
        return;
    }
    struct node *loaded[9] = {mount("data", &mall)};
    KASSERT(loaded[0]);
    loaded[0]->meta.uid = 1000;
    loaded[0]->meta.mode = 0700;
    // A reused child slot can precede its parent. Validation bounds depth.
    for (unsigned pass = 0; pass < 8; pass++)
        for (unsigned i = 0; i < 8; i++)
            if ((live.map & (1u << i)) && !loaded[i + 1] && loaded[live.parent[i]]) {
                struct node *n = publish(loaded[live.parent[i]], live.inode[i], cache[i]);
                KASSERT(n);
                loaded[i + 1] = n;
                n->index = i;
            }
    writable = true;
    if (probe_mode) {
        u8 flag[512];
        KASSERT(io(false, 8189, flag, 1));
        cut = flag[0] == 1;
    }
    log_start("MOUNT", "MallFS seq=");
    serial_number(live.seq);
    serial_write("\n");
}
