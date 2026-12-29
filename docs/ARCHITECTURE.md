# MallOS kernel architecture

## M7.2 loading and appearance

The host retains symbolized application ELFs. The USTAR builder uses
llvm-objcopy to remove debug sections on separate copies before boot.
This keeps the archive within the tested low-memory launch budget.
The kernel splash and Core console start in Graphite. MallShell can
switch colour tables independently using a checked station preference.
See [MallUI](MALLUI.md) for the flags and [the renderer](RENDERER.md)
for repaint and picking.

Both UEFI images still boot the same ELF. After the M1 role banner, the
kernel runs the dependency-ordered checks in [boot.c](../kernel/boot.c).
The boot thread supervises the demonstrations. After collection it supervises the shell or reports server state.
The idle thread runs when nothing else is ready.

## CPU and interrupts

The GDT has kernel and user code/data pairs and a 64-bit TSS. The I/O
bitmap offset denies user port access. Double fault, NMI, machine check
and the kernel breakpoint probe have separate IST stacks. All 256 IDT
entries use interrupt gates. Only vector 128 accepts software interrupts
from CPL 3. Vector 129 is a kernel reschedule request. The assembly stub
normalizes error codes, saves registers and segment selectors and clears
DF. The C dispatcher returns the selected frame for IRETQ. Ring 3 entries
use the running thread's TSS.RSP0. Unexpected kernel faults panic with
vector, error, RIP, CS, RSP and CR2 for page faults. User exceptions
terminate the offending process. NMI, machine check and double fault
remain fatal.

Before frame allocation, a static supervisor page-table window in PML4
slot 510 gives access to physical ACPI tables and uncached APIC registers.
The kernel checks table checksums, reads MADT addresses and the ISA timer
override, masks both PICs and routes PIT channel 0 via the IOAPIC to
local APIC vector 32. EOI precedes scheduling. Tick-derived uptime measures
delivered interrupts. Long masked intervals can lose ticks.

## Memory ownership

The Limine map supplies two bitmaps for eligibility and current availability.
Only entire usable 4 KiB pages below 4 GiB qualify. Reserved entries override
usable ranges. Frame zero, loader data, firmware, kernel and framebuffer
stay outside the pool. Every new VM page is zeroed.

A kernel-owned four-level root retains the boot higher half. All roots
share the supervisor half, including a pinned slot 509 for the 2 MiB
RW/NX heap. The heap uses 16-byte alignment, first fit, splitting and
adjacent coalescing. CR0.WP enforces read-only mappings. Private lower
halves enforce user permissions and W^X. Mapping changes invalidate the
local TLB and empty private tables are pruned. Switching roots reloads CR3.
Reaping frees stacks off the dead stack. Collection frees the entire
inactive private tree and releases the PCB.

## Execution and scheduling

Interrupt exclusion serializes the fixed 32 TCBs and 16 PCBs. IDs increase
across slot reuse. Process state is computed from the live threads.
Running takes precedence over ready, then blocked. A new process has no
threads yet. Exit marks all threads dead and retains a zombie status for
the parent. Orphaned children belong to the kernel. Each scheduled thread
has a 16 KiB kernel stack except the boot thread on Limine's stack.
FXSAVE64/FXRSTOR64 preserve x87 and SSE. OSXSAVE and FSGSBASE are disabled.
The integer-only kernel never uses SIMD outside the explicit register test.

Four logical FIFO queues use level and arrival sequence in a bounded TCB
scan. Levels 0–3 represent urgent, interactive, normal and background work.
New workers start at 2. The configurable quanta default to 1, 2, 4 and
8 ticks. Spent slices survive a yield or sleep. Expiration demotes one
level, rotating at the bottom. Higher priority wakeups preempt on the tick.
Every 64 ticks a boost resets levels and slices, merging by least service over the preceding interval with FIFO ties.
Idle is excluded from queue selection until all queues are empty.
The scheduler counts actual switches, preemptions, boosts, demotions,
wait and run ticks. Diagnostics capture process and thread state over COM1
and a subset on screen.

## Executables

M2 originally embedded three separately linked static ELF64 files in kernel rodata.
M3 replaces this packaging with the initrd described below. The loader accepts
little-endian x86-64 ET_EXEC with 1–8 page-aligned PT_LOAD segments in
[0x400000, 0x800000), R/RX/RW only. It bounds file and memory sizes,
rejects overlap and requires an entry within file-backed executable bytes.
The zeroed remainder covers BSS. The user heap begins at 0x10000000.
Each user thread gets a private 4 KiB NX stack separated by a guard page,
an initial SysV-aligned RSP and the entry argument in RDI. Threads share
their process root. See the [syscall reference](SYSCALLS.md).

## M3 boot and drivers

The root bus driver binds a writable transitional VirtIO block function
only in Q35 slot 5. The EFI image remains read-only. The legacy port
transport uses one polling split queue, FLUSH and a pinned bounce buffer.
The timeout resets the device and quarantines its static DMA memory.
No user process can issue raw requests. Device IDs increase at boot.
Probe status, vector, capacity and optional read, write, IRQ and control
callbacks live in device.h. /dev entries expose the numeric IDs only.
ISA overrides are applied to both i8042 ports. They share a 128-entry
FIFO under IRQ exclusion. Overflow evicts the oldest event.

Limine loads one USTAR module. scripts/initrd.py sorts regular files below
bin and assets, fixes times and permissions, and puts eight lowercase hex
digits of FNV-1a in each file's uname. The kernel checks header sums,
payload checks, lengths, paths and two end blocks before starting init.
Checksums detect corruption and provide no authentication. The VFS mounts
the archive at /boot and uses a 96-node static cache. Executable indexes
now resolve to read-only /boot/bin paths. M2's ELF checks still apply.

## MallFS v1

The image is a dedicated 4 MiB raw file with 512-byte sectors. All
integers are little endian. scripts/qemu.py creates new empty images
exclusively. The kernel never reformats invalid media. Sector 0 consists
of MLFS, version 1, allocation bitmap and generation (four u32 words),
eight 48-byte directory entries (name[32], kind, mode, UID, length),
eight u32 block checksums, eight parent IDs (zero for root and otherwise inode + 1), 44 reserved bytes and FNV-1a of bytes 0–507.
The /data directory binds inode i to one block in sectors 16+8i
through 23+8i. Each allocated block is read ahead into a resident cache
and checked in full. Directory mode is 0700 and file mode is 0600 for UID 1000.

Before write-back, flush the new metadata in sector 2 and block in 3–10.
Flush sector 1 containing LOG1, index and generation, zero padding and
the same record checksum. Then write and flush home locations and finally
clear and flush sector 1. Recovery validates the committed pair before
idempotent replay. This assumes atomic sector writes and working flush.
The last three sectors are reserved for disposable test controls and
block probes. No database or multi-file transaction is provided.

## Scheduling, synchronization and IPC

The M3 kernel stays single-CPU. Spin locks save and mask interrupts.
Mutexes are exclusive acquisitions of the reader-writer lock. Each
thread checks up to four acquisitions against strictly increasing
ranks and enforces reverse release order. Recursive acquisition, reverse
order and wrong-owner release fail immediately. Tests deliberately make
three rejected calls. Do not sleep with a spin lock or exit holding a lock.
Counting semaphores and condition variables use a wait key in the TCB.
Condition wait atomically drops the associated mutex, parks the thread
and reacquires it before returning. Check predicates in a loop.

Syscall waiters on a channel keep their kernel continuation on the
thread stack and yield via vector 129. Wakeup requeues all matching
blocked threads. Closed peers wake them too. The channel owns its page,
and bit 9 marks borrowed leaf PTEs so page-table teardown cannot free
the frame twice. No executable shared mapping exists. Process exit closes
descriptors and disconnects the endpoint before the parent can reap it.
See [the M3 ABI](SYSCALLS.md) for limits and return values.

## Native graphics and MallUI

The same kernel boots both roles. Standalone Core retains the M2
screen and reports driver and service state over serial. A provisioned
Core displays the M4 diagnostics. After init
exits and the core snapshot is displayed, the workstation supervisor
starts /boot/bin/shell.elf at CPL 3. User code allocates and owns the
back buffer. The kernel validates dirty rectangles and copies scanlines
via the direct map. No raw framebuffer mapping is shared. The input
loop restores a small saved cursor patch, redraws changed controls and
presents the cursor again. It sleeps two ticks on an empty FIFO.

### Workstation pointer

The legacy i8042 path integrates signed deltas from the framebuffer
centre, inverts the PS/2 vertical axis and clamps to visible pixels.
It adds no acceleration. A host position before capture has no absolute
relationship to that centre. Graphical launchers enable Q35 VMPort on
workstations and leave GTK's redundant cursor off. The kernel probes the
version and device ID after PS/2 setup. The Ring 0 VMMouse driver drains
four-word reports on auxiliary notifications, bounded by the 1,024-word
queue. The PS/2 bytes signal pending reports in this mode. They never
add a second displacement. A missing device or invalid queue status
leaves or restores the relative path. The keyboard and user ABI are
unchanged. The implementation follows the QEMU 8.2.2
[GTK motion handler](https://github.com/qemu/qemu/blob/v8.2.2/ui/gtk.c#L882-L948)
and [VMPort mouse](https://github.com/qemu/qemu/blob/v8.2.2/hw/i386/vmmouse.c).

GTK removes window margins and display scaling before normalizing each
axis using the full surface extent. MallOS rounds
`(value * extent + 32767) / 65535` using integer division and clamps to
`extent - 1`. The resulting event coordinates drive both the tip and
half-open widget bounds. The 9 × 18 arrow mirrors inward as needed.
The renderer, save-under buffer and dirty rectangle share the same
bounds. Selection uses glyph advances and the current horizontal scroll
origin. Password selection always uses the mask width.

### Drawing and controls

user/graphics.c provides clipped surfaces, lines, fills, borders, glyphs
and alpha masks. The four ASCII faces in assets/atlas were rasterized
from DejaVu Sans with scripts/font.py on the build host. The bundled
[font license](../assets/font-license) covers the glyphs. The checkout
includes the atlas for offline builds. MallOS draws the logo and floor
illustration procedurally. No host rendering engine runs in the guest.

user/ui.h defines colors, spacing, layout stacks, view focus and controls.
User code composes labels, panels, indicators and dialogs with the
controls. Dispatch skips disabled items, supports reverse Tab and
returns a button index on keyboard activation or matching press and
release. Text controls track insertion points with a 64-byte bound.
The shell reads assets/station via the VFS. The wider layout shows
the floor illustration, while smaller screens center the form alone.
Submission clears the secret. In the legacy no-NIC profile login stays
unavailable. The networked path is described below.

## MallFS v2

The v1 path remains available on 8,192-sector volumes. Other sizes require
v2 metadata. Neither mount path formats media. Use scripts/mallfs.py for
offline creation or copy migration to a new file. The default v2 data
pool is 128 MiB, shared by 1,024 inodes with 31-byte components. For
example, 30 shops with 5,000 inventory rows of 256 bytes each would use
about 37 MiB, leaving room for account, registry and history files.
One file may use the entire available pool. Budget retention separately.
The VFS keeps 96 additional slots for the other mounts.

Sector 0 holds MLFS, version, inode and block counts, generation, table
checksum and padding with an FNV-1a checksum of the first 508 bytes.
The 640 sectors at 672 hold 1,024 64-byte inodes and 32,768 pairs of
next block and data hash. Each inode contains the ABI info, parent ID,
first and last block numbers and a reserved word. Links are one-based
with zero for free and UINT32_MAX for the last allocated block. Blocks
start at sector 1312. Eight trailing sectors are reserved. The kernel
validates parent and block chains, checks for aliases and rebuilds the
allocation bitmap on mount. Data is fetched and checked on demand.

A single SAVE of at most 4096 bytes may span two blocks. The kernel
stages the new header at sector 2, changed table sectors starting at 3
and data at 643 and 651, flushes, then commits and flushes LOG2 at 1.
The checksummed commit identifies the generation, dirty sectors and
destination blocks. Replay overlays the journal on home tables, checks
the complete candidate and logged data before writing home, flushes
and clears the journal with another flush. This covers one operation,
including unlink of a fragmented chain. Any uncertain commit disables
writes until remount. The same atomic-sector and flush assumptions as
v1 apply. Checksums are for accidental corruption. The resident tables
and staged copy trade 640 KiB and linear verification for simple recovery.

## M4 Ethernet

Q35 slot 6 accepts the transitional 1af4:1000 transport. The driver
negotiates MAC and STATUS only, using the 10-byte header and two polling
split queues of at most 256 entries each. Pinned 2 KiB slots never
cross a page. The guest checks ring continuity, submitted descriptors,
completion counts and frame lengths before dispatch, and recycles RX
storage after the callback. TX returns AGAIN until polling frees space.
Invalid queue state or three seconds without TX completion resets the
adapter. Reset failure takes the device offline. The serialized poll
owner must bound work and call net_poll regularly. nettest is a separate
boot selection for raw Ethernet tests only.

The private frame relay in scripts/lan.py uses inherited Unix socket
pairs, a bounded output buffer per port and no host TCP/IP endpoint.
Each QEMU has separate UEFI variables, a v2 data disk, monitor, CPU trace
and serial output. A deadline and context manager bound the test and
reap child processes. The relay has no physical or device LAN uplink.

## lwIP port

The kernel links the selected IPv4 core and Ethernet sources from lwIP
2.2.1. The freestanding port uses NO_SYS, one interface, no forwarding,
no gateway, no DHCP and no IP fragmentation. The virtual NIC configuration
selects a private static address 10.77.0.N/24 where N is the final MAC
octet. Node 1 is the server. This address is transport configuration and
has no authentication authority. Packets use a 1500-byte MTU. Only the
poll owner enters ethernet_input and sys_check_timeouts. Socket callbacks
must share the single CPU interrupt exclusion with this poller. sys_now
uses the 500 Hz tick counter in milliseconds. iptest exercises the raw
API before user-space integration and has no access to credentials.

## TCP endpoints

A kernel thread polls the NIC every tick when sockets are active.
The socket layer buffers one receive window per endpoint, acknowledges
consumption to lwIP only after a successful protected copy and sends
using TCP_WRITE_FLAG_COPY. Accepted streams remain private to the
listener until accepted. Monotonic handles are checked against the PCB
after each sleep. See SYSCALLS.md for the ABI and limits.

## Guest cryptographic platform

Only kernel-selected CAP_PRIVATE processes get 64 KiB private stacks
with guard pages. Other programs retain 4 KiB stacks. Each boot mixes
48 fresh bytes from the host OS through fw_cfg, 32 RDRAND bytes with
bounded retries and 16 timer interrupt TSC samples into BearSSL's
SHA-256 HMAC_DRBG in Ring 3. Neither jitter nor the wall clock is relied
on for entropy. Missing firmware entropy or RDRAND fails startup. The
host, firmware, virtual CPU and kernel are trusted. Seed buffers are
cleared after use. Do not resume cloned snapshots of an initialized
guest. Time comes from Limine's boot epoch plus delivered PIT ticks.
A paused VM or prolonged IRQ masking can cause clock drift. This is a
development environment without a trusted anti-rollback clock.

## Native Core Server listener

When the server image sees slot 6 the kernel starts the network poller
and launches /boot/bin/core.elf at CPL 3 after the standard checks.
The kernel alone can grant this service private configuration, listening,
file and server rights. The service owns the listener and up to twelve
independent nonblocking TLS engines. It limits work per peer per pass,
times out inactive connections and releases state on disconnect.
HELLO must name the certificate-derived peer ID. A second active
connection with the same ID is refused. Correlations must increase
within each direction of request flow. The test-only check profile is
an independent Ring 3 TLS client with no listener or file authority.
It also serves as the temporary maintenance client for [development
password rotation](SECURITY.md#development-password-rotation). The host
stages verifiers on a server copy. Only Core can publish account records
through its existing journaled append path. No workstation receives the
hash set. A normal boot cannot use the new maintenance operation.

## Native workstation path

A networked workstation starts the same polling thread and passes
its numeric station ID into shell.elf with private configuration and
client socket capabilities. A standalone launch has neither authority.
The shell connects to the isolated LAN's fixed core endpoint. It drives
connect, server validation, HELLO, login, replay, subscription, heartbeat
and logout from the input loop using bounded nonblocking steps. Text
input remains local until submission over a verified stream. Login and
event state come from MallProto replies. Only the server grants rights.

M7.1 allows one outstanding heartbeat per connection at a two-second
cadence. The client consumes correlated TLS replies before checking age.
At four seconds without a reply, it marks the screen delayed, clears
previews, cancels confirmations and blocks commands. At seven seconds
it shows Reconnecting. It requires a new correlated heartbeat sent
after detecting the delay and answered in under four seconds, then a
fresh authorized page cycle. The same channel retains its ordered event
subscription and cursor. No mutation is retried. A 12-second silence,
socket failure or TLS failure discards the session and clears the feed.
Retries start after half a second and double up to eight seconds.
A replacement stream requires mTLS, fresh login, replay and subscription.
Core still uses four and twelve seconds for presence. An authenticated
USER_ACTIVE flag reports actual shell key or button activity. Background
refresh and plain probes cannot renew inactivity. Core checks expiry
and account status first and never alters absolute lifetime. Heartbeats
checkpoint last-seen to the log once per minute and update RAM on each
reply. Fresh login by the same account after interruption requests the
gap from the last applied cursor. Explicit logout forgets this cursor.
The five most recent authorized summaries display server UTC and
sequence. Planned routes display the assigned access but cannot send
device commands. The network carries no simulated device traffic.

## Networked server console

The Ring 3 listener owns the display once the networked Core is ready.
It periodically samples the server-only runtime counters and volume
capacity, walks the current connection slots and enabled registry, and
displays the results in MallUI. Stale peers are excluded from online.
Login totals come from applying verified records, including replay.
Successful rechecks for administrative operations do not create logins.
Failed verifications include failed administrator password rechecks.
Database size is the committed count times the fixed record size.
Only aggregate statistics are printed to the local console.

## M5 operations

The M4 sections above describe the one-interface baseline. With the
optional M5 launcher, the server sees two PCI devices. The same poll
owner handles each independent VirtIO queue pair, dispatches Ethernet
to its corresponding lwIP interface and runs the timer wheel once.
Source subnet, destination interface and listener address are all
checked. See [segmentation](NETWORK.md#m5-isolated-device-segment).
There is no forwarding route. No workstation sees field packets.

Core is the sole database writer and the only process with the field
key. It reconstructs the versioned registry before opening listeners.
The [catalog schema](DATABASE.md#m5-mall-catalog) gives each object
a stable ID. The host model describes one fictional building. The
zone and floor keys anchor geometry, shops and simulated adapters.
The tenant account's unit associates it with a public shop. Future
meter, lighting and PA records can reference these same anchors.
Future inventory can use the unit as its tenant scope. Historical
reports can use committed event IDs.

The gateway authenticates reports before updating the channel sequence
or last-heard time. A changed report appends one typed state record
that includes its audit envelope. Repeated identical reports update
only volatile freshness and preview data. A fault starts one case per
device. Additional causes while open are correlated in a cause mask.
Loss of signal, controller loss, forced opening and holding a door
open have distinct bits. Restoring the condition clears active bits.
The case remains open until an operator acknowledges and then resolves
it on a fresh, clear device. The resolution snapshot also enters a
64-entry recent history. Later faults receive a new incident ID.

Commands require an exact version and confirmation. Core commits the
pending request before writing to the simulator. Only a matching
authenticated receipt can confirm it. Explicit refusal is failed.
An unanswered request after 1,500 guest ticks or a pending request
found on reboot becomes unknown. A timed-out operation is never
automatically reissued. Normal telemetry remains authoritative for
the observed state. The simulator never writes to MallDB.

MallShell uses a single nonblocking session for M4 traffic, correlated
[pages](MALLPROTO.md#m5-operations) and scoped live events. Updates
invalidate the client cache. Periodic reads also refresh timestamps
and presence without extending idle lifetime. On link loss, authentication,
the visible model and image buffers are cleared. Reauthentication
performs event recovery followed by a fresh scoped catalog. The map
uses the same integer transform and clipped bounds for painting and
hit testing. Controls keep the pressed action until release. Keyboard
navigation uses the existing MallUI dispatch path.

### Resource bounds

No process, thread, socket, heap, IPC or filesystem limits were raised.
The kernel retains 16 processes, 32 threads, a 2 MiB heap, eight IPC
channels of eight messages, 128 input events and 32 socket descriptors.
Core has a 32 MiB growth ceiling, MallShell 16 MiB. The 1280 by 720
surface costs 3,686,400 bytes per buffer. Core permits 12 independent
workstation TLS peers and one active field stream. Each NIC has two
256-descriptor queues with 2,048-byte slots in static storage.
lwIP retains a 1 MiB pool and 96 packet buffers. Readiness work
is bounded to four field packets and four messages per peer per loop.
TCP applies backpressure. Each TLS stream has a 4 KiB send queue.
Events wait when 1 KiB is queued. The durable event cursor supports
256 in-memory replay summaries. The client has one outstanding data
page and four preview buffers. A preview occupies 192 bytes. The
gateway retains only the newest frame per camera. No image data enters
the append log. Motion uses the existing cursor dirty rectangles.

## M6 deployment supervision

The launcher holds the exclusive profile lock. LiveLAN overrides
the test relay's strict port-closure policy. It handles child exit,
EOF, reset and broken pipe by unregistering the affected workstation
socket, discarding that port's queues and reaping the child. Closing
Core ends the context, which requests QEMU quit for the remaining
guests and stops the simulator thread. Each launcher owns only its
own child handles, selector and private control endpoints. The
workstation command endpoint accepts one decimal node ID and the
launcher validates membership and checks for an existing process
before opening the provisioned volume. The main loop serializes
starts with removals. The LAN continues with only Core present.

The guest heartbeat and event policy is unchanged. There is no host
write to guest presence state, session records or storage. Losing
TCP connectivity cannot trigger process cleanup. A QEMU process
exit is distinct from the guest's eventual heartbeat expiry.

## M6 gateway and energy

The authenticated Field adapter table accepts meter, ordinary light
and PA report formats alongside the earlier cameras and doors. Core
now reads up to four 4096-byte batches per service pass. One such
pass can drain the 11680-byte lwIP receive window. It retains a
partial record and checks each complete record separately. Core
also polls after password verification so a group of five expensive
Argon2id checks cannot run back to back without field service. The
two-second stale and six-second offline policies are unchanged.
The service still bounds work per loop and never buffers images on disk.

Energy uses a separate 360-slot Core-only file and one 256-byte
journaled write per interval. See DATABASE.md for integration and
retention and MALLPROTO.md for bounded reads. A report timestamp
identifies its source interval. Core UTC identifies history windows
and incident transitions. State transitions, including recovery,
remain part of the ordinary hash-chained incident workflow.

### Extended workstation cache

MallShell learns the schema from the authenticated subscription reply.
It serializes page requests by correlation, validates page types and
bounds, and resets the cache on logout or disconnect. Directory IDs
join to immutable geometry. The tenant branch fetches its own products
and movements. Operational roles read filtered snapshots and only
meter-authorized roles request energy and schedules. Operational history
has a separate staging array to avoid partial pages on display.
History backfill shares the same single outstanding read, yields to
refresh and camera polling and is capped at 20 older samples per guest
second. Live readings and controls never wait on a full backfill.

The energy chart plots aggregate sampled endpoint watts where every
selected meter reported. Time on the horizontal axis is UTC. Grid
values are kW. Peak is the maximum of simultaneous stored sample sums.
Energy is the sum of available stored watt-ms increments divided by
3600000000 for kWh, displayed to three decimals. Missing coverage is
flagged and chart lines break over sampling gaps. Current load uses
online meters only. The selected meter total is cumulative.

### Core observability

The v2 console joins the kernel snapshot to the in-memory catalog,
client send queues, replay cursors, timers and gateway state. History
used counts retained sequence positions. Lag is the largest difference
between the current committed sequence and an authenticated subscriber's
cursor. Queued bytes are unsent application data across TLS peers.
Command outcomes, schedule dispatches and errors are runtime counters.
Database size counts 256-byte audit rows. Free blocks cover the entire
volume. The replay indicator reflects the startup chain check. Journal
read and append failures are counted separately from transport errors.
The maximum successful journal write and gateway sweep durations use
delivered 500 Hz ticks and include blocking and preemption. They are
not host wall-clock latency percentiles. The local console receives
no per-user payloads or credentials.

## M7 display, service and measurement paths

The boot path paints the actual initialization phase before starting
user services. The shell owns a logical 1280 × 720 surface. Its native
font, icon, control and motion code lives in [MallUI](MALLUI.md).
Presentation and absolute input use the same scaled layout when the EFI
framebuffer is larger. The login, workstation and Core panels execute
in the guest. QEMU supplies the framebuffer and input devices.

For the [digital twin](RENDERER.md), authenticated plan and state pages
travel from Core to user/client.c. The shell builds an open-roof mesh,
transforms it using the current camera, rasterizes colour, depth and
location ID, then composites the controls. The 2D map reads the same
places. Picking an ID changes a local selection. A later confirmed action
uses the existing command path through Core. The simulator has no GUI
authority. The host test harness issues inputs and inspects serial output
and visible pixels.

The production kernel uses MLFQ. Only explicit benchmark roles enter
the [scheduler experiments](SCHEDULER.md). Kernel task switching saves
and restores the floating-point state used by user/raster.c. Core's
local diagnostics show live queue, memory and service counters. See
[the concept matrix](OS_CONCEPTS.md) and [ABI changes](SYSCALLS.md).

## M7.1 field journal

Core may write up to 16 distinct device transitions together in one
4096-byte MallFS2 transaction. Each retains its own MallDB sequence,
previous digest, validation and event. Duplicate targets force a flush
with one exception. A confirmed controller response can describe both
a changed device state and confirmation of the same pending request.
The two rows occupy one transaction only if the second snapshot differs
solely in version and outcome and the requester, station and request
match. The original request always commits before dispatch. Refusals,
timeouts and policy changes remain single writes. Core flushes
before returning to client processing. A failed write disables the
gateway. The batch is private to the single Core service, and only
committed records enter history. Journal diagnostics use independent TSC
deltas alongside PIT ticks because syscall IRQ exclusion can hide stalls.

After processing at most four inbound messages for a peer, Core gives
its queued replies a nonblocking TLS send opportunity before work for
another peer or another field sweep. This reduces the time a finished
heartbeat response can spend behind durable storage operations.
