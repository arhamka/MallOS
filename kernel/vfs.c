#include "vfs.h"
#include "device.h"
struct node nodes[NODE_LIMIT];
static const struct filesystem rootfs = {.name = "root"}, devfs = {.name = "devices"};
bool same(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}
static bool component(const char *name) {
    if (!*name || same(name, ".") || same(name, ".."))
        return false;
    for (unsigned i = 0; name[i]; i++)
        if (i >= 31 || name[i] <= 32 || name[i] == '/')
            return false;
    return true;
}
static struct node *child(struct node *p, const char *name) {
    for (unsigned i = 1; i < NODE_LIMIT; i++)
        if (nodes[i].parent == p && same(nodes[i].meta.name, name))
            return &nodes[i];
    return NULL;
}
struct node *publish(struct node *parent, struct info meta, const void *data) {
    if (!parent || parent->meta.kind != DIR || !component(meta.name) || child(parent, meta.name))
        return NULL;
    for (unsigned i = 1; i < NODE_LIMIT; i++)
        if (!nodes[i].parent) {
            nodes[i] = (struct node){meta, parent, parent->fs, data, 0};
            return &nodes[i];
        }
    return NULL;
}
static struct info named(const char *name, unsigned kind) {
    struct info m = {.kind = kind, .mode = kind == DIR ? 0555 : 0444};
    unsigned i = 0;
    while (i < 31 && name[i]) {
        m.name[i] = name[i];
        i++;
    }
    return m;
}
struct node *mount(const char *name, const struct filesystem *fs) {
    if (!component(name) || !fs)
        return NULL;
    struct node *n = publish(nodes, named(name, DIR), NULL);
    if (n)
        n->fs = fs;
    return n;
}
static long walk(const char *path, struct node **out, unsigned create) {
    if (*path++ != '/')
        return INVALID;
    struct node *p = nodes;
    while (*path) {
        if (p->meta.kind != DIR)
            return NOT_DIR;
        char part[32] = {0};
        unsigned i = 0;
        while (*path && *path != '/') {
            if (i == 31)
                return INVALID;
            part[i++] = *path++;
        }
        if (!component(part))
            return INVALID;
        struct node *next = child(p, part);
        if (!next) {
            if (!create || *path)
                return MISSING;
            if (!p->fs->create)
                return DENIED;
            return p->fs->create(p, part, out, create);
        }
        p = next;
        if (*path && !*++path)
            return INVALID;
    }
    *out = p;
    return 0;
}
long resolve(const char *path, struct node **out) {
    return walk(path, out, false);
}

static long path_call(struct process *p, struct frame *f) {
    char path[PATH_LIMIT];
    unsigned i;
    for (i = 0; i < sizeof(path); i++) {
        if (!copy_user(p, path + i, f->rdi + i, 1))
            return BAD_ADDRESS;
        if (!path[i])
            break;
    }
    if (i == sizeof(path))
        return INVALID;
    u64 flags = f->rsi;
    bool unlink = f->rax == UNLINK;
    if ((same(path, "/data/core") || same(path, "/data/energy") || same(path, "/data/frame.ppm")) && (unlink || !(p->caps & CAP_SERVER)))
        return DENIED;
    if (!unlink && flags != 0 && flags != F_WRITE && flags != (F_CREATE | F_WRITE) &&
        flags != (F_DIRECTORY | F_CREATE | F_WRITE))
        return INVALID;
    bool preference=same(path,"/data/display");
    if (preference && (unlink || !(p->caps & CAP_DISPLAY_PREFS) || (flags&F_DIRECTORY)))
        return DENIED;
    if (!preference && (unlink || flags) && !(p->caps & CAP_FILES))
        return DENIED;
    int fd = 0;
    while (fd < FD_LIMIT && p->fd[fd].node)
        fd++;
    if (!unlink && fd == FD_LIMIT)
        return TOO_MANY;
    struct node *n;
    long e = walk(path, &n, !unlink && (flags & F_CREATE) ? (flags & F_DIRECTORY ? DIR : REG) : 0);
    if (e)
        return e;
    unsigned access = n->meta.mode >> (p->uid == n->meta.uid ? 6 : 0);
    if (!(access & 4) || ((flags || unlink) && (!(access & 2) || n->parent == nodes)))
        return DENIED;
    if (!unlink && flags && n->meta.kind != (flags & F_DIRECTORY ? DIR : REG))
        return INVALID;
    if (unlink) {
        for (int i = 1; i < NODE_LIMIT; i++)
            if (nodes[i].parent == n)
                return BUSY;
        if (!n->fs->remove)
            return DENIED;
        for (int j = 0; j < PROCESSES; j++)
            for (int k = 0; k < FD_LIMIT; k++)
                if (processes[j].fd[k].node == n)
                    return BUSY;
        return n->fs->remove(n);
    }
    p->fd[fd] = (struct file_descriptor){n, 0, flags};
    return fd;
}
long file_call(struct frame *f) {
    struct process *p = current->owner;
    if (f->rax == OPEN || f->rax == UNLINK)
        return path_call(p, f);
    if (f->rdi >= FD_LIMIT)
        return BAD_FD;
    struct file_descriptor *d = p->fd + f->rdi;
    struct node *n = d->node;
    if (!n)
        return BAD_FD;
    u64 dst = f->rsi, len = f->rdx;
    switch (f->rax) {
    case SEEK_FILE:
        if (n->meta.kind != REG || dst > n->meta.size)
            return INVALID;
        return d->pos = dst;
    case CLOSE:
        *d = (struct file_descriptor){0};
        return 0;
    case STAT:
        return store_user(p, dst, &n->meta, sizeof(struct info)) ? 0 : BAD_ADDRESS;
    case LIST:
        if (n->meta.kind != DIR)
            return NOT_DIR;
        for (unsigned i = d->pos; i < NODE_LIMIT; i++)
            if (nodes[i].parent == n) {
                if (!store_user(p, dst, &nodes[i].meta, sizeof(struct info)))
                    return BAD_ADDRESS;
                d->pos = i + 1;
                return 1;
            }
        return 0;
    }
    if (n->meta.kind != REG || !len || len > 4096)
        return INVALID;
    if (f->rax == SAVE) {
        if ((p->caps & CAP_DISPLAY_PREFS) && !(p->caps & CAP_FILES) &&
            (d->pos || len!=4 || !same(n->meta.name,"display")))
            return DENIED;
        if (n->parent && n->parent->parent == nodes && same(n->parent->meta.name,"data") &&
            same(n->meta.name,"core") && (!(p->caps & CAP_SERVER) || d->pos != n->meta.size))
            return DENIED;
        if (!(d->flags & F_WRITE) || !n->fs->change)
            return DENIED;
        u8 tmp[4096];
        if (!copy_user(p, tmp, dst, len))
            return BAD_ADDRESS;
        long r = n->fs->change(n, d->pos, tmp, len);
        if (r > 0)
            d->pos += r;
        return r;
    }
    if (d->pos >= n->meta.size)
        return 0;
    if (len > n->meta.size - d->pos)
        len = n->meta.size - d->pos;
    u8 tmp[4096];
    const u8 *src;
    if (n->fs->read) {
        if (!n->fs->read(n, d->pos, tmp, len))
            return IO_ERROR;
        src = tmp;
    } else
        src = n->data + d->pos;
    if (!store_user(p, dst, src, len))
        return BAD_ADDRESS;
    d->pos += len;
    return len;
}
void vfs_init(void) {
    nodes[0] = (struct node){.meta = named("/", DIR), .fs = &rootfs};
    struct node *dir = mount("dev", &devfs);
    KASSERT(dir && !mount("dev", &devfs));
    for (unsigned i = 0; i < ndevices; i++) {
        struct info m = named(devices[i]->name, REG);
        m.size = sizeof(devices[i]->id);
        KASSERT(publish(dir, m, &devices[i]->id));
    }
}
