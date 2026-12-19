#pragma once
#include "task.h"
struct node;
struct filesystem {
    const char *name;
    long (*change)(struct node *, unsigned, const void *, unsigned);
    long (*create)(struct node *, const char *, struct node **, unsigned);
    long (*remove)(struct node *);
    bool (*read)(struct node *, unsigned, void *, unsigned);
};
struct node {
    struct info meta;
    struct node *parent;
    const struct filesystem *fs;
    const u8 *data;
    unsigned index;
};
#define NODE_LIMIT (1024 + 96)
extern struct node nodes[NODE_LIMIT];
bool mount_v2(void);
long capacity(struct frame *);
bool same(const char *, const char *);
struct node *publish(struct node *, struct info, const void *);
struct node *mount(const char *, const struct filesystem *);
long resolve(const char *, struct node **);
long file_call(struct frame *);
void vfs_init(void);
void initrd(const u8 *, size_t);
void mallfs_init(void);
