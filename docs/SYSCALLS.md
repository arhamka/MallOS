# MallOS syscall ABI

A 64-bit Ring 3 caller executes `int $0x80` with the call number in RAX,
arguments in RDI, RSI and RDX. Unused arguments are ignored.
RAX returns a signed 64-bit result. Other integer registers, the user stack
and flags are restored by the interrupt stub and IRETQ. Inline assembly
uses memory and condition-code clobbers. See [the shared numbers](../kernel/include/abi.h),
[dispatcher](../kernel/syscall.c) and [C wrappers](../user/runtime.h).

| RAX | Name | RDI | RSI | Result |
|---:|---|---|---|---|
| 0 | PID | | | Process ID |
| 1 | TID | | | Thread ID |
| 2 | OUTPUT | Buffer VA | Bytes | 1–256 printable ASCII bytes written as one PID-prefixed COM1 line. Requires CAP_OUTPUT |
| 3 | YIELD | | | 0 after rejoining the current queue |
| 4 | SLEEP | Ticks | | 0 after at least 1–30,000 requested ticks |
| 5 | EXIT | Status 0–127 | | Terminates all threads in this process |
| 6 | GROW | 4096 | | Base VA of one new zeroed RW/NX page. Limit 256 pages by default, 4096 with CAP_VIDEO or 8192 with CAP_SERVER. The server limit takes precedence. |
| 7 | THREAD | Executable user VA | Argument | New TID. The entry receives the argument in RDI on its own stack |
| 8 | THREAD_EXIT | | | Terminates this thread. The last live thread exits the process with status zero |
| 9 | CLOCK | | | Delivered timer ticks since PIT setup, nominally 500 Hz |
| 10 | SPAWN | Program index | Argument | Child PID. CAP_SPAWN permits worker (1), fault (2) or IPC peer (3) |
| 11 | WAIT | Child PID | | Nonblocking collection returns status once, or AGAIN while live |
| 12 | KILL | Child PID | | 0 after terminating a live direct child with status 9. Requires CAP_SPAWN |

The kernel starts init (index 0) from the read-only archive. Children
inherit its UID and CAP_OUTPUT. Only the peer also gets CAP_IPC. A denied capability is logged before
the handler runs. A fault terminates the process with status 128 + vector.
Every successful thread or process entry must explicitly exit. There is
no caller to return to. Heap pages are released at process collection.

| Negative result | Meaning |
|---:|---|
| -1 | Capability denied |
| -11 | Child still live, process or thread resources unavailable |
| -12 | Page allocation or heap quota failure |
| -14 | Inaccessible source range or non-executable thread entry |
| -22 | Invalid size, status, content, program or child |
| -38 | Unknown call number |

OUTPUT checks its length before copying. Each page is walked in the
caller's root with the user bit required at every level. A failed copy
produces no partial output. Kernel handlers use the supervisor direct map.
Interrupt exclusion protects these short operations on the single CPU.

## M3 calls

The M2 numbers remain stable. All scalar words are 64-bit registers.
Struct layouts below use little-endian 32-bit fields. A failed output
range check returns BAD_ADDRESS before consuming a record. Private memory
is accessed through checked supervisor aliases. No syscall maps the
hardware framebuffer or grants port access.

| RAX | Operation | RDI | RSI | RDX | Result |
|---:|---|---|---|---|---|
|13|INPUT|event destination|||32 or AGAIN when empty|
|14|OPEN|NUL path|flags||descriptor 0–7|
|15|CLOSE|fd|||0|
|16|READ|fd|destination|1–4096|bytes or 0 at EOF|
|17|SAVE|fd|source|1–4096|bytes written at current offset|
|18|LIST|directory fd|info destination||1 entry or 0 at end|
|19|STAT|fd|info destination||0|
|20|UNLINK|NUL path|||0 after removal|
|21|CONNECT|numeric name|1 create, 0 join||0|
|22|SEND|source|1–64 bytes||bytes queued|
|23|RECEIVE|destination|1–64 bytes||one message, FULL retains it|
|24|PIPE_PUSH|source|1–64 bytes||bytes written|
|25|PIPE_PULL|destination|1–64 bytes||available bytes, 0 at EOF|
|26|SHARE||||RW/NX shared page at 0x20000000|
|27|SIGNAL|positive 31-bit mask|||0 after setting bits|
|28|OBSERVE|positive 31-bit mask|||matching bits, consumed|
|29|SCREEN||||height in upper 32 bits and width below|
|30|PRESENT|area pointer|||0 on success|

Init has output, spawn, IPC and file modification authority. The
disposable probe also grants init input. Only the kernel starts the
drawing probe and shell with CAP_VIDEO. The shell receives CAP_INPUT.
Both have CAP_OUTPUT. READ requires owner or other read permission.
Mutation requires CAP_FILES and a writable filesystem. OPEN flags are
0 for reading, 1 for read/write, 3 to open or create, 7 to open or
create a directory. Existing files keep their length. No append or
implicit truncation. Paths are absolute, at most 95 bytes, with nonempty
1–31 byte components. Dot components and trailing slashes are invalid
except the root slash. Info consists of a 32-byte NUL-padded name followed
by kind (1 directory, 2 file), mode, UID and size. Directory deletion
requires an empty directory. Opening any handle prevents deletion.

An event holds type, code, down, mods, ch, x, y, buttons, in that order.
Type 1 uses translated set 1 make codes with bit 7 marking E0. Down is
1 on press or repeat. Modifiers use bits 0–3 for Shift, Ctrl, Alt and
Caps Lock. Ch carries US ASCII on press including 8, 9, 10 and 27.
Arrow keys use codes 200, 203, 205 and 208. Type 2 supplies bounded
absolute pixel coordinates from relative motion. Buttons use bits 0–2
for left, right and middle. Input requires writable memory and CAP_INPUT.

IPC operations require CAP_IPC. One process may attach to one of eight
channels. The creator's direct child of the same UID can join once.
A channel contains one eight-message FIFO, one 256-byte stream, flags
and an optional shared page. Use one direction per FIFO. Queue space,
data and notifications block by parking the thread. Peer exit wakes
waiters and permits buffered reads to drain. New writes fail with
IO_ERROR. Last detach frees the frame and queue storage.

PRESENT takes signed x, y, width, height. Only positive rectangles wholly
inside the display are valid. GROW must first cover the complete packed
0x00RRGGBB canvas at 0x10000000. Pitch and native channel conversion
are handled by the driver. See user/runtime.h for wrappers. Applications
define application(long), and returning exits with zero. print accepts
%s, %u and %% within the existing 256-byte OUTPUT limit.

Additional errors are MISSING (-2), IO_ERROR (-5), BAD_FD (-9),
BUSY (-16), NOT_DIR (-20), TOO_MANY (-24) and FULL (-28).

## M4 storage

31 CAPACITY takes a writable pointer in RDI to six u32 fields (version,
inode count, free inodes, block count, free blocks, block bytes). Returns
zero or MISSING without v2. 32 SEEK_FILE takes fd and absolute byte
offset in RDI and RSI. Returns the new position, INVALID for directories
or positions beyond EOF, or BAD_FD. SAVE and READ retain the 4096-byte
per-call limit. Repeated calls can span all available v2 blocks.

## TCP sockets

The stream ABI uses a separate 32-entry system pool with process-owned
positive IDs. CAP_NET is required throughout. CAP_LISTEN is additionally
required for bind, listen and accept. All errors are negative. The user
register order is RDI, RSI, RDX. Only TCP over the isolated LAN is exposed.

| Number | Call | Arguments | Result |
|---|---|---|---|
|33|SOCK_OPEN|none|new socket or TOO_MANY|
|34|SOCK_BIND|id, port 1024–65535|zero or BUSY|
|35|SOCK_LISTEN|id, backlog 1–16|zero|
|36|SOCK_ACCEPT|id|new nonblocking stream|
|37|SOCK_CONNECT|id, node 1, port|zero when connected, repeat after AGAIN|
|38|SOCK_SEND|id, source, 1–4096|positive bytes copied, possibly partial|
|39|SOCK_RECV|id, destination, 1–4096|bytes copied, zero on EOF|
|40|SOCK_SHUTDOWN|id|close write half|
|41|SOCK_CLOSE|id|release handle|
|42|SOCK_TIMEOUT|id, ticks 0–30000|set wait limit for each call|

Default nonblocking operations return AGAIN. Positive wait limits park
the caller in one-tick increments and return TIMED_OUT (-110) at expiry.
Close a timed-out connection to cancel the underlying TCP attempt.
Connection failure reports IO_ERROR. Foreign or closed handles return
BAD_FD. Termination closes even unaccepted streams. A failed receive
copy leaves queued bytes intact. The kernel poll thread serializes raw
callbacks with syscalls using single-CPU interrupt exclusion. It only
starts for socket-enabled boot profiles.

## Private platform calls

CAP_PRIVATE is reserved for kernel-selected service images. SEED (43)
takes a writable 208-byte destination and exact length in RDI and RSI.
Only one successful call is allowed per boot. WALL_TIME (44) returns
Unix seconds or IO_ERROR. NODE_CONFIG (45) copies the selected QEMU
firmware file opt/mallos/node to a writable buffer and returns the byte
count. Capacity must be 1–32768. Missing configuration fails closed.
No ordinary process can select arbitrary firmware data.

46 BOOTSTRAP uses the NODE_CONFIG buffer ABI for the server's initial
hashed account file or a separately staged MPW1 verifier batch during
maintenance. Requires CAP_SERVER. CAP_SERVER also permits
growth up to 32 MiB for memory-hard password checking. Guest programs
outside the trusted server cannot open or delete /data/core.

47 TEST_INPUT copies a disposable fixture from opt/mallos/check only for
the separate check boot profile with CAP_TEST. No normal server or
workstation application has that permission. The maintenance client uses
this interface for the current development administrator credential on
a temporary VM. It still authenticates and confirms each change over TLS.

48 RUNTIME_STATS (CAP_SERVER) copies a struct runtime_stats to RDI or
returns BAD_ADDRESS. Seven u64 counters give RX frames, TX frames,
network errors, free pages, heap bytes, switches and uptime seconds.
Six MAC octets, carrier availability and the last IPv4 octet follow.
The current network is fixed at 10.77.0.0/24. The syscall carries no
session or credential data. The networked service additionally holds
CAP_VIDEO. Its first anonymous allocation is the software canvas.

49 MALL_CONFIG takes the NODE_CONFIG buffer ABI and requires CAP_SERVER.
It selects opt/mallos/mall. Missing data returns MISSING and leaves
legacy unconfigured boots available.

SOCK_BIND retains its two arguments. TCP 9000 selects Core eth1 and
requires CAP_SERVER plus CAP_LISTEN. All other ports bind eth0.
RUNTIME_STATS adds the device carrier byte after the station IP octet.

50 DEVICE_KEY uses the private buffer convention for opt/mallos/gateway,
a per-run 32-byte simulator key available only to CAP_SERVER.

M6 preserves the INPUT event size. For absolute POINTER events, code
1 means wheel up and 2 means wheel down. Zero remains motion or button
input. The PS/2 keyboard now delivers the extended Page Up and Page
Down keys (201 and 209). Relative mouse motion is unchanged.

M6 also fills three previously unused tail bytes of RUNTIME_STATS
after device carrier. These are the counts of occupied process slots,
non-UNUSED thread slots and READY threads, respectively. No capability
or structure size changed. The local Core console samples these values.

## M7 display preferences

No new syscall numbers. The ELF loader grants CAP_DISPLAY_PREFS to
MallShell alone. OPEN accepts the exact regular file /data/display
for read and write there. SAVE is limited to one four-byte record
at offset zero for this client. There is no general CAP_FILES grant
or unlink access. The worker probe verifies denied creation. See
[the stored format](DATABASE.md#m7-display-record).

## M7 telemetry and display permissions

RUNTIME_STATS remains restricted to Core. The four padding bytes after
ready in the 72-byte x86-64 runtime_stats structure now hold queue
counts for levels 0 through 3, excluding idle and the running thread.
Their sum is ready. Service serial samples add summed positive brk
growth in bytes, allocated TCP endpoint slots and peak input queue
occupancy since the driver self-test. User bytes include the graphics
backbuffer and omit executable segments and stacks.

OPEN permits only the workstation shell with CAP_DISPLAY_PREFS to
access /data/display, even when an app has CAP_FILES. Write operations
there are size restricted. The four bytes store a marker, version,
display bits and the complement. /data/frame.ppm is Core-only like
/data/core and /data/energy. UNLINK denies all four paths.

## M7.1 display preference

DISPLAY_PROFILE is appended to the ABI, with CAP_VIDEO. No caller
pointer is accepted. A dedicated one-byte fw_cfg file selects Quality
(0), Balanced (1) or Performance (2). Missing and malformed values
select Balanced. It cannot select a credential file or change authority.
