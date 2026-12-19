#include "vfs.h"
#include "device.h"

// Single writer under syscall IRQ exclusion. Sector 1 is the commit point.
// The redo image overlays home metadata until validation succeeds.
enum { INODES = 1024, BLOCKS = 32768, DATA = 1312, HOME = 672, LOG = 3, PAGES = 640 };
struct inode {
    struct info info;
    u32 parent, first, last, reserved;
};
struct tables {
    struct inode file[INODES];
    struct link { u32 next, hash; } fat[BLOCKS];
};
struct header {
    u32 magic, version, inodes, blocks, generation, checksum, reserved[121], check;
};
struct journal {
    u32 magic, generation, block[2], dirty[PAGES/32], reserved[103], check;
};
_Static_assert(sizeof(struct tables) == PAGES * 512 && sizeof(struct header) == 512 &&
               sizeof(struct journal) == 512, "v2 layout");
static struct tables live, stage;
static struct header head;
static struct journal redo;
static struct capacity space;
static u8 page[2][4096], scratch[4096];
static u32 used[BLOCKS/32];
static bool mounted, writable, cut;
static const struct filesystem fs;

static u32 hash(const void *data, unsigned n) {
    const u8 *p = data;
    u32 h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}
static bool io(bool write, unsigned sector, void *p, unsigned count) {
    for (unsigned i = 0; i < count; i++)
        if (transfer(&disk, write, sector + i, (u8 *)p + i*512, 512) != 512)
            return false;
    return true;
}
static unsigned lba(unsigned b) {
    return DATA + (b - 1) * 8;
}
static bool fetch(unsigned b, u8 *dst) {
    return io(false, lba(b), dst, 8) && hash(dst, 4096) == live.fat[b-1].hash;
}
static bool dirty(unsigned i) {
    return redo.dirty[i/32] & (1u << (i%32));
}
static void mark(const void *p) {
    unsigned i = ((const u8 *)p - (const u8 *)&stage) / 512;
    redo.dirty[i/32] |= 1u << (i%32);
}
static bool write_set(bool home) {
    for (unsigned i = 0; i < 2; i++)
        if (redo.block[i] && !io(true, home ? lba(redo.block[i]) : LOG+PAGES+i*8, page[i], 8))
            return false;
    for (unsigned i = 0; i < PAGES; i++)
        if (dirty(i) && !io(true, (home ? HOME : LOG)+i, (u8 *)&stage+i*512, 1))
            return false;
    return io(true, home ? 0 : 2, &head, 1) && !disk.control(0);
}
static bool apply(void) {
    struct journal clear = {0};
    return write_set(true) && io(true, 1, &clear, 1) && !disk.control(0);
}
static struct inode *begin(unsigned i) {
    stage = live;
    memset(&redo, 0, sizeof(redo));
    mark(&stage.file[i]);
    return &stage.file[i];
}
static void account(void) {
    memset(used, 0, sizeof(used));
    space = (struct capacity){2, head.inodes, head.inodes, head.blocks, head.blocks, 4096};
    for (unsigned i = 0; i < head.inodes; i++)
        if (live.file[i].info.kind)
            space.free_inodes--;
    for (unsigned i = 0; i < head.blocks; i++)
        if (live.fat[i].next) {
            used[i/32] |= 1u << (i%32);
            space.free_blocks--;
        }
}
static bool commit(void) {
    if (!writable || head.generation == UINT32_MAX)
        return false;
    writable = false;
    redo.magic = 0x32474f4c;
    redo.generation = ++head.generation;
    redo.check = hash(&redo, 508);
    head.checksum = hash(&stage, sizeof(stage));
    head.check = hash(&head, 508);
    if (!write_set(false) || !io(true, 1, &redo, 1) || disk.control(0))
        return false;
    if (cut) {
        log_start("TEST", "Durable MallFS commit before home write\n");
        for (;;)
            __asm__ volatile("hlt");
    }
    if (!apply())
        return false;
    live = stage;
    account();
    writable = true;
    return true;
}
static unsigned block_at(const struct inode *f, unsigned offset) {
    if (!f->first || offset >= f->info.size)
        return 0;
    if (offset/4096 == (f->info.size-1)/4096)
        return f->last;
    unsigned b = f->first;
    for (unsigned i = offset/4096; i; i--)
        b = live.fat[b-1].next;
    return b;
}
static bool read_data(struct node *n, unsigned pos, void *dst, unsigned len) {
    while (len) {
        unsigned b = block_at(&live.file[n->index], pos);
        if (!b || !fetch(b, scratch))
            return false;
        unsigned bytes = 4096 - pos%4096;
        if (bytes > len)
            bytes = len;
        memcpy(dst, scratch + pos%4096, bytes);
        dst = (u8 *)dst + bytes;
        pos += bytes;
        len -= bytes;
    }
    return true;
}
static unsigned allocate(void) {
    for (unsigned i = 0; i < (head.blocks+31)/32; i++)
        if (~used[i]) {
            unsigned b = i*32 + __builtin_ctz(~used[i]) + 1;
            return b <= head.blocks ? b : 0;
        }
    return 0;
}
static long change(struct node *n, unsigned pos, const void *src, unsigned len) {
    if (pos > n->meta.size || !len || len > 4096)
        return INVALID;
    struct inode *f = begin(n->index);
    unsigned end = pos + len;
    // No holes and at most 4096 bytes per call, hence at most one new block.
    for (unsigned i = 0; pos < end; i++) {
        unsigned b = block_at(&live.file[n->index], pos & ~4095u);
        if (!b) {
            b = allocate();
            if (!b)
                return FULL;
            if (f->last) {
                mark(&stage.fat[f->last-1]);
                stage.fat[f->last-1].next = b;
            } else
                f->first = b;
            f->last = b;
            stage.fat[b-1].next = UINT32_MAX;
            memset(page[i], 0, 4096);
        } else if (!fetch(b, page[i]))
            return IO_ERROR;
        unsigned bytes = 4096 - pos%4096;
        if (bytes > end-pos)
            bytes = end-pos;
        memcpy(page[i] + pos%4096, src, bytes);
        src = (const u8 *)src + bytes;
        pos += bytes;
        mark(&stage.fat[b-1]);
        stage.fat[b-1].hash = hash(page[i], 4096);
        redo.block[i] = b;
    }
    if (end > f->info.size)
        f->info.size = end;
    if (!commit())
        return IO_ERROR;
    n->meta = f->info;
    return len;
}
static long create(struct node *dir, const char *name, struct node **out, unsigned kind) {
    unsigned i = 0;
    while (i < head.inodes && live.file[i].info.kind)
        i++;
    if (i == head.inodes)
        return FULL;
    struct inode *f = begin(i);
    *f = (struct inode){.info = {.kind=kind, .mode=kind == DIR ? 0700 : 0600, .uid=1000},
                        .parent = dir->parent == nodes ? 0 : dir->index + 1};
    for (unsigned j = 0; name[j]; ++j)
        f->info.name[j] = name[j];
    struct node *n = publish(dir, f->info, NULL);
    if (!n)
        return FULL;
    if (!commit()) {
        memset(n, 0, sizeof(*n));
        return IO_ERROR;
    }
    n->index = i;
    *out = n;
    return 0;
}
static long remove_file(struct node *n) {
    struct inode *f = begin(n->index);
    unsigned b = f->first;
    while (b && b != UINT32_MAX) {
        struct link *p = &stage.fat[b-1];
        mark(p);
        b = p->next;
        *p = (struct link){0};
    }
    *f = (struct inode){0};
    if (!commit())
        return IO_ERROR;
    memset(n, 0, sizeof(*n));
    return 0;
}
static const struct filesystem fs = {"mallfs2", change, create, remove_file, read_data};

static bool valid(void) {
    if (head.magic != 0x53464c4d || head.version != 2 || head.check != hash(&head, 508) ||
        !head.inodes || head.inodes > INODES || !head.blocks || head.blocks > BLOCKS ||
        disk.units != DATA + head.blocks*8 + 8 || head.checksum != hash(&stage, sizeof(stage)))
        return false;
    memset(used, 0, sizeof(used));
    for (unsigned i = 0; i < INODES; ++i) {
        struct inode *f = &stage.file[i];
        struct info *m = &f->info;
        if (!m->kind)
            continue;
        if (i >= head.inodes || m->uid != 1000 || !m->name[0] || m->name[31] ||
            same(m->name, ".") || same(m->name, "..") ||
            (m->kind == DIR ? m->mode != 0700 || m->size :
             m->kind != REG || m->mode != 0600 || m->size > head.blocks*4096))
            return false;
        for (char *p = m->name; *p; p++)
            if (*p <= 32 || *p == '/')
                return false;
        unsigned id = f->parent;
        for (unsigned d = 0; id; d++) {
            if (id > head.inodes || d >= head.inodes || stage.file[id-1].info.kind != DIR)
                return false;
            id = stage.file[id-1].parent;
        }
        for (unsigned j = 0; j < i; j++)
            if (stage.file[j].info.kind && stage.file[j].parent == f->parent &&
                same(m->name, stage.file[j].info.name))
                return false;
        unsigned b = f->first, last = 0;
        for (unsigned off = 0; off < m->size; off += 4096) {
            if (!b || b > head.blocks)
                return false;
            u32 mask = 1u << ((b-1)%32);
            if (used[(b-1)/32] & mask)
                return false;
            used[(b-1)/32] |= mask;
            last = b;
            b = stage.fat[b-1].next;
        }
        if (last != f->last || b != (last ? UINT32_MAX : 0))
            return false;
    }
    for (unsigned i = 0; i < BLOCKS; i++)
        if (!!stage.fat[i].next != !!(used[i/32] & (1u << (i%32))))
            return false;
    return true;
}
static bool recover(void) {
    if (!io(false, 1, &redo, 1))
        return false;
    if (!redo.magic) {
        for (unsigned i = 0; i < sizeof(redo); i++)
            if (((u8 *)&redo)[i])
                return false;
    } else if (redo.magic != 0x32474f4c || redo.check != hash(&redo, 508))
        return false;
    if (!io(false, redo.magic ? 2 : 0, &head, 1))
        return false;
    for (unsigned i = 0; i < PAGES; i++)
        if (!io(false, (dirty(i) ? LOG : HOME)+i, (u8 *)&stage+i*512, 1))
            return false;
    if (!valid())
        return false;
    if (redo.magic) {
        if (redo.generation != head.generation)
            return false;
        for (unsigned i = 0; i < 2; i++) {
            unsigned b = redo.block[i];
            if (b && (b > head.blocks || !stage.fat[b-1].next ||
                      !io(false, LOG+PAGES+i*8, page[i], 8) ||
                      hash(page[i], 4096) != stage.fat[b-1].hash))
                return false;
        }
        if (!apply())
            return false;
        log_start("PASS", "MallFS v2 replay\n");
    }
    live = stage;
    account();
    return true;
}
bool mount_v2(void) {
    static struct node *loaded[INODES+1];
    if (!recover())
        return false;
    if (probe_mode) {
        if (!io(false, disk.units-3, scratch, 1))
            return false;
        cut = scratch[0] == 1;
    }
    loaded[0] = mount("data", &fs);
    KASSERT(loaded[0]);
    loaded[0]->meta.uid = 1000;
    loaded[0]->meta.mode = 0700;
    unsigned left = head.inodes - space.free_inodes;
    while (left)
        for (unsigned i = 0; i < head.inodes; i++) {
            struct inode *f = &live.file[i];
            if (f->info.kind && !loaded[i+1] && loaded[f->parent]) {
                struct node *n = publish(loaded[f->parent], f->info, NULL);
                KASSERT(n);
                n->index = i;
                loaded[i+1] = n;
                --left;
            }
        }
    mounted = writable = true;
    log_start("MOUNT", "MallFS v2 generation=");
    serial_number(head.generation);
    serial_write(" free_blocks=");
    serial_number(space.free_blocks);
    serial_write("\n");
    return true;
}
long capacity(struct frame *f) {
    if (!mounted)
        return MISSING;
    return store_user(current->owner, f->rdi, &space, sizeof(space)) ? 0 : BAD_ADDRESS;
}
