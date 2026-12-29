// This is a workstation preference, never an account or authorization record.
static unsigned profile;
static bool quiet,performance,prefer3,prefer_ortho;
static const char *saved;
static void load_preferences(void) {
    unsigned char b[4];
    if (load_file("/data/display",b,sizeof(b))!=sizeof(b) || b[0]!='M' || b[1]!=1 ||
        b[2]>=128 || b[3]!=(b[2]^255)) return;
    compact=b[2]&1;
    reduced_motion=b[2]&2;
    performance=b[2]&4;
    prefer3=b[2]&8;
    prefer_ortho=b[2]&16;
    quiet=b[2]&32;
    midnight=b[2]&64;
    print("Display preferences=%u",b[2]);
}
static void save_preferences(void) {
    unsigned char flags=compact+2*reduced_motion+4*performance+8*prefer3+16*prefer_ortho+32*quiet+64*midnight;
    unsigned char b[4]={'M',1,flags,flags^255};
    long fd=open_file("/data/display",F_WRITE|F_CREATE);
    bool ok=fd>=0 && write_file(fd,b,sizeof(b))==sizeof(b);
    if (fd>=0) close_file(fd);
    saved=ok ? "Saved on this workstation":"Could not save on this disk";
    print("Display save=%u flags=%u",ok,flags);
}
