# MallOS viva guide

## M7.2 design review

**What is the cost of a theme switch?** It changes the palette and
invalidates cached scene colours. Geometry, depth tests and picking
remain the same. Rounded masks and glyphs are reusable. Show the
[paired measurements](M72_REPORT.md) and distinguish guest paint time
from elapsed host seconds.

**Can a bad preference grant a role?** The checked display record
controls presentation. Invalid records fall back to defaults. Core
checks the authenticated session and unit scope on each operation.

**Why reduce the boot archive?** The low-memory loader ran out of
space before entering the kernel. Removing debug sections from copies
of user programs reduced the USTAR while retaining host symbols.
A clean rebuild and a real 128 MiB boot test different properties.

Open the [OS matrix](OS_CONCEPTS.md), [scheduler trials](SCHEDULER.md),
[renderer notes](RENDERER.md) and [test record](TEST_REPORT.md).
Begin with one observation, explain the mechanism, then name its limit.

## Boot and execution

**Why call this an operating system if Linux launches it?** Linux runs
the emulator and test tools. The guest boots its own x86-64 kernel
from an EFI disk. MallOS sets its page tables, installs interrupt gates,
schedules workers and handles the system calls from Core and MallShell.
Show the no-NIC boot and the serial isolation checks. No Linux kernel
or desktop is inside the guest.

**What does Limine do?** OVMF finds the EFI application on the disk.
Limine reads the boot configuration and loads the ELF kernel and the
initial archive. kernel/boot.c consumes the supplied memory map,
framebuffer and role. An unrecognized role enters the panic path.

**Why split Ring 0 and Ring 3?** The kernel can install mappings, issue
privileged instructions and program devices. Applications enter through
a controlled call interface. kernel/syscall.c checks capabilities and
user pointers. A test worker attempting privileged execution faults,
while other tasks continue.

**Process versus thread?** A process owns an address space, descriptors
and capabilities. A thread owns a saved register context and stack.
kernel/process.c and kernel/task.c implement the two lifetimes.
Switching also preserves the floating-point state used by the renderer.
The tests exercise finite process and thread pools on one virtual CPU.

**How is a thread chosen?** The kernel takes the first runnable thread
from the highest nonempty MLFQ level. Budgets are 1, 2, 4 and 8 ticks.
Exhaustion demotes work. A periodic boost every 64 ticks limits long
waits in the measured loads. It gives no hard real-time deadline.

**Which scheduler won?** Ask which workload and metric matter. In the
original mixed trials MLFQ averaged 10.3 ms to first service against
17.7 for RR and 375.7 for FCFS. RR achieved the higher normalized
fairness index. FCFS needed fewer changes on equal CPU jobs. The lab
runs real kernel threads with timed sleeps modeling I/O. A delivered
tick is nominally 2 ms. Host wall time includes virtualization delays.

**What makes an address private?** The physical allocator tracks frames.
Four levels of page tables map virtual addresses to frames with privilege
and write permissions. A process can map the same virtual address as a
peer to a different frame. kernel/virtual.c and kernel/user.c enforce
the mapping and user ranges. The physical pool is bounded below 4 GiB.

**What happens on an interrupt?** The IOAPIC routes timer interrupts to
the configured vector. Assembly preserves the interrupted context.
The CPU handler acknowledges the event and the scheduler may select a
different saved frame. The return restores that context. Masked
interrupts can affect elapsed tick counts.

**What does a driver contribute?** It translates a hardware interface
into a service. The keyboard, PS/2 mouse and absolute VMMouse feed input
events. VirtIO block requests reach a separate writable disk. Network
queues exchange Ethernet frames. The framebuffer presents pixels.

**How do local tasks communicate safely?** kernel/ipc.c supplies bounded
channels and shared mappings. The boot test exchanges 1,024 messages
and checks reclamation. kernel/sync.c implements wait keys, semaphores,
conditions and reader/writer locking. The controlled race demonstrates
a lost update and its correction. Single-CPU success does not establish
multicore correctness.

**How does MallFS recover?** The initrd is immutable. MallFS v2 places
bounded updates in a redo journal and flushes before installing home
blocks. Recovery checks validity and replays committed data. An
interrupted transaction and a corrupted record are separate cases.
Invalid media must fail closed. Test only disposable copies.

## Distributed services

**How does a packet reach Core?** The guest VirtIO driver exchanges
descriptors with QEMU. lwIP implements the guest network stack and
kernel sockets give the process an owned endpoint. The launcher joins
private socket pairs. Only Core has the field-facing second NIC.

**Why authenticate a computer and a person?** Mutual TLS verifies both
peer identities. Core also binds HELLO to the pinned, enrolled station.
A person then authenticates with a salted Argon2id verifier. The token
belongs to the connection. A usable certificate grants no user's role.
An offline CA issues development certificates. The host remains trusted.

**What is in a MallProto frame?** A 24-byte header carries length,
version, type, sequence and correlation ID. The decoder enforces size
and ordering. A reply refers to a request. A server event uses the
durable event cursor for later synchronization. See MALLPROTO.md.

**Can a modified client submit a hidden command?** It can ask. Core
checks the active user record, operation, module grant and object scope.
The gateway then checks registration, kind, operable flag, value,
version, fresh state and pending work. An old version or repeated
request cannot execute twice. A timeout has an uncertain outcome.

**How do we know one shop cannot read another shop's stock?** Core
selects the inventory book using the signed-in account's unit. It also
filters pages, event replay and reports. Administrative audit feedback
redacts private details. scripts/inventory_test.py creates a second
tenant on throwaway media and tests cross-unit access and competing
updates. Role switching alone would be insufficient evidence.

**Where are the 76 devices?** scripts/simulator.py models 24 cameras,
28 ordinary doors, eight meters, eight lights and eight PA endpoints.
A challenge and authenticated, sequenced reports bind the simulator
stream. The gateway correlates outcomes and publishes scoped changes.
The workstations never receive a raw device-control socket. There is
no real video source, loudspeaker or protected emergency command.

**How does a restart keep other guests working?** Each guest has its
own process, identity, disk and LAN port. A closed station loses its
session. Core ages the missing heartbeat and records the disconnect.
The launcher reopens the same member, which authenticates again and
resynchronizes. Core exit ends its own deployment.

**Where is the audit trail?** Core appends ordered 256-byte MallDB
records on MallFS. Replay checks record integrity and rebuilds service
state. Tests verify that the earlier byte prefix survives restart.
The chain cannot independently detect a trusted host replacing the
whole volume with an older valid one.

## Graphics and evaluation

**Who draws the GUI?** Guest code composes a logical RGB surface from
cached font coverage, line icons and native controls. The presentation
path transfers it to the framebuffer. The larger display mode scales
that same layout. Pointer coordinates map back into logical space.

**How does a plan become a scene?** Each authorized record retains its
ID. user/twin.h builds slabs, partitions, units and markers from the
same coordinates used by the plan. It offsets heights by floor order.
Changing the animated gap moves a marker and its floor together.

**What happens to a vertex?** user/raster.c projects the point onto
the camera's three basis axes. Near-plane clipping happens before
division. Perspective scales lateral coordinates by focal length
divided by distance, so distant objects shrink. Orthographic scale is
constant. Edge tests decide which pixel centers lie inside a triangle.

**How does a click select a visible object?** A nearer fragment wins
the depth test and writes its location ID beside its depth. The shell
reads that pixel after converting the pointer to viewport coordinates.
A movement threshold separates click and drag. Selection may subscribe
to a tile, while a command requires a separate review.

**What makes the twin live?** Authorized state changes invalidate the
cached materials. Meter readings cross configured warning and abnormal
bands, confirmed light levels change zone colour, and active incidents
change markers. Stale readings must be treated as unavailable. A
restored signal may still have a case awaiting acknowledgement.

**Why use software rendering?** It works on a simple EFI framebuffer.
Static geometry, culling, clipping, cached frames and reduced detail
keep it usable. A 726 × 410 scene has colour, depth and ID storage in
a page-rounded 3,575,808-byte allocation. A failed reservation leaves
the 2D plan available. The measured orbit rate differs from the 10 Hz
demo capture rate.

**How was the hour measured?** scripts/reliability.py uses the host
monotonic clock after six guests and the simulator are ready. It logs
UTC and resource samples, changes devices and inventory, exercises
reports and orbits, and deliberately replaces WS-06 once. Startup and
final audit replay are outside the measured interval. Inspect the
duration, final presence check and independent replay together. A
short rehearsal alone proves no hour-long result.

**What would you improve next?** Add a verified archival policy before
daily or monthly summaries. Introduce account-private export storage
before CSV. Evaluate other physical display sizes and multicore safety
independently. The current system assumes virtual hardware, a trusted
host and an isolated fictional site.

## M7.1 interactive reliability

**Why did the hour-long tests miss the logout?** The earlier tests used
private X servers and an extended test policy. A live WSLg desktop,
five issued identities and a slow physical disk create different
conditions. In M7 a seven-second gap could clear the station before
it read a queued response. Core allowed a twelve-second heartbeat gap.
An 8.8-second Core pause reproduced the logout on all five stations.
The original host stall has no synchronized Windows trace.

**Can the workstation trust cached data?** The operator may keep the
screen for orientation. MallShell marks it stale, clears confirmations
and blocks commands. Recovery requires a fresh reply on the original
authenticated connection and a state refresh. Core still checks expiry
and revocation. A broken stream requires sign-in. Review the audit
before issuing another command if an earlier outcome is uncertain.

**Does batching lose history?** One journal transaction can hold up
to sixteen distinct 256-byte transitions. Each keeps its own sequence
and record hash. Publication waits for a durable write. The command commits
before dispatch. A positive result can share a transaction with the
matching device observation. Both history rows survive replay. A failed flush remains a storage fault.

**Why measure host and guest time?** The kernel masks interrupts during
some storage operations. One observed write took 1.72 billion cycles
while the guest counted one timer tick. Compare host elapsed time,
guest ticks and the host's I/O pressure. Cycle counts alone have no
fixed conversion to wall time across machines.

**What does Balanced buy?** The paired WSLg tests used two moving
views and all 76 devices. Mean draw plus copy fell from 24.156 to
19.118 guest ms. The summed QEMU resident set fell from 2,081 to
1,379 MiB. The median login rose from 2.065 to 2.399 seconds in those
runs. Performance can reduce moving raster work further. Picking uses
the corresponding ID buffer. Check M71_PERFORMANCE.md for controls.

**Where does Windows stop?** MallOS.exe reads the adjacent ini and
calls a restricted set of operations in Ubuntu. The controller owns
the deployment lock and the isolated LAN. Linux and Windows are trusted
hosts. Guest application permissions still come from Core. A new PC
needs WSLg, QEMU, OVMF and an independently provisioned installation.
