#include "vfs.h"
static const struct filesystem tar = {.name = "ustar"};

static bool octal(const u8 *s, unsigned n, u64 *v) {
    *v = 0;
    while (n--) {
        if (*s < '0' || *s > '7')
            return false;
        *v = *v * 8 + *s++ - '0';
    }
    return !*s;
}

static bool header(const u8 *p, u64 *len, u64 *mode) {
    u64 expected, sum = 0;
    for (int i = 0; i < 512; i++)
        sum += i >= 148 && i < 156 ? 32 : p[i];
    return octal(p + 148, 6, &expected) && sum == expected &&
           same((const char *)p + 257, "ustar") && p[263] == '0' && p[264] == '0' && !p[345] &&
           octal(p + 124, 11, len) && octal(p + 100, 7, mode);
}
static bool payload(const u8 *p, unsigned n) {
    u32 hash = 2166136261u;
    for (unsigned i = 0; i < n; i++)
        hash = (hash ^ p[512 + i]) * 16777619u;
    for (int i = 7; i >= 0; i--, hash >>= 4)
        if (p[265 + i] != "0123456789abcdef"[hash & 15])
            return false;
    return true;
}
static bool unpack(const u8 *p, size_t n) {
    if (n % 512 || n > 16 * 1024 * 1024)
        return false;
    struct node *root = mount("boot", &tar);
    if (!root)
        return false;
    while (n >= 1536 && p[0]) {
        u64 len, mode;
        if (!header(p, &len, &mode) || len > n - 1536)
            return false;
        bool dir = p[156] == '5';
        if (dir ? (len || mode != 0555)
                : (p[156] != '0' || (mode != 0444 && mode != 0555) || !payload(p, len)))
            return false;
        struct info m = {.kind = dir ? DIR : REG, .size = len, .mode = mode};
        struct node *parent = root;
        unsigned at = 0, i = 0;
        for (; i < 100 && p[i]; i++) {
            if (p[i] == '/') {
                if (dir && !p[i + 1])
                    break;
                char path[48] = "/boot/";
                memcpy(path + 6, m.name, 32);
                if (dir || parent != root || resolve(path, &parent))
                    return false;
                memset(m.name, 0, 32);
                at = 0;
            } else {
                if (at == 31)
                    return false;
                m.name[at++] = p[i];
            }
        }
        if (i == 100 || !publish(parent, m, p + 512))
            return false;
        unsigned step = 512 + ((len + 511) & ~511ULL);
        n -= step;
        p += step;
    }
    if (n < 1024)
        return false;
    while (n--)
        if (*p++)
            return false;
    return true;
}
void initrd(const u8 *p, size_t n) {
    KASSERT(p && n >= 2048);
    u8 bad[512];
    u64 len, mode;
    memcpy(bad, p, 512);
    bad[0] ^= 1;
    KASSERT(!header(bad, &len, &mode));
    KASSERT(unpack(p, n));
    struct node *file;
    KASSERT(!resolve("/boot/assets/station", &file) && file->meta.size);
    KASSERT(!payload(file->data - 512, file->meta.size - 1));
    log_start("PASS", "USTAR validation and mount\n");
}
