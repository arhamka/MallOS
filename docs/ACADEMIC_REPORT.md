---
title: MallOS
subtitle: Unified Smart Shopping Mall Operating System
---

# MallOS engineering report

![Tideway Arcade rendered by the guest workstation](evidence/m7/twin/exploded.png)

# Abstract

MallOS is an x86-64 teaching operating system for a fictional shopping
mall. Its purpose is to make operating system mechanisms visible in a
distributed workload. An operator can locate a failed camera on a floor
plan, inspect the corresponding event on another workstation, replace
one client and verify the history after a server restart. Each step
depends on the guest kernel and its services.

A single Core server mediates authenticated workstations and 76
simulated endpoints. The native interface presents four floors and
30 shops through a 2D plan and a software-rendered interactive model.
Both use the same identifiers. A permission boundary at Core limits
which state a workstation receives and which actions it can request.

The evaluation combined controlled failures, 18 kernel scheduler boots,
repeated user sessions, graphical interaction and separate continuous
exercises under hardware virtualization and software emulation.
A single Balanced orbit averaged 31.88 frames per second under KVM
and 30.07 under TCG. The six-guest deployments ran for 3,614.855 and
3,615.003 monotonic seconds. Each completed 26 confirmed commands
and independently replayed its previous audit history. These results
apply to the tested virtual machines and synthetic site.

## Reading guide

Sections 1–3 define the problem and architecture. Sections 4–7 follow
the kernel, persistent storage and authenticated service paths. Sections
8–10 examine the interface, renderer and operational workflows. Sections
11–15 present the experiments, results and engineering limits. The
repository includes the source, captured frames and underlying trials.

# 1  Introduction and objectives

## The operating problem

Consider a security operator who sees a camera lose its signal. A manager
needs to know whether the failure has already been acknowledged. A shop
tenant needs accurate inventory but has no reason to see the camera.
If one workstation stops responding, the remaining users should continue
to work. If the server restarts, it should be possible to establish what
was requested, what was confirmed and what remains uncertain.

This scenario turns a familiar coordination problem into a test of
scheduling, protection, device handling, storage and networking. The
project proposal [1] defines a minimum demonstration in which users
operate several networked machines. MallOS makes the division of work
observable through guest diagnostics, camera and device histories,
private reports and the effect of a workstation disconnect.

## Objectives

1. Boot two roles from a common freestanding kernel and run their
   applications in isolated user address spaces.
2. Preserve identities, shop ownership and persistent history as
   workstations join, disconnect and return.
3. Represent one authorized catalog as both a navigable plan and an
   interactive model, including live conditions and failures.
4. Measure scheduler behavior, graphical latency, resource use and
   recovery using real guest execution with repeatable inputs.

## Scope

The deployment models one fictional building. Only predefined synthetic
cameras, ordinary staff doors, common-area meters, lights and announcement
zones participate. No physical control path exists. Emergency, fire
and evacuation devices are outside the system. The trusted host provides
virtual hardware, provisioning, simulation and test observation.

# 2  System requirements and architecture

## Execution platform

The reference environment was Ubuntu 24.04 in WSL with QEMU, OVMF,
Clang, LLD, NASM, LLVM tools, mtools and Python 3.12. The guest uses
freestanding C and x86-64 assembly. Limine 8.7.0 loads the kernel.
The project pins lwIP 2.2.1, BearSSL 0.6 and Monocypher 4.0.2 [6–8].
MallUI draws its own widgets and graphics. Standard operation uses a
1280 × 720 framebuffer. A separate 1920 × 1080 configuration exercises
scaling and pointer conversion.

For the interactive deployment Core receives 192 MiB and each
workstation 128 MiB on KVM or 160 MiB on TCG. Each guest uses one virtual CPU. A Windows Forms
launcher checks the Ubuntu installation and boot images, then requests
a group launch through WSL. A Linux controller holds the profile lock.
Closing the Windows window leaves Core and its peers running. This
boundary keeps the OS, authentication and rendering in the guests.

## One server, two segments

| Component | Responsibility |
|---|---|
| Workstations | Three or five guests, each with an identity, volume, user session and local display |
| Core | Station authentication, authorized views, event sequence, persistent data and command checks |
| Field simulator | A host process generating reports and replies for the fictional catalog |
| Host launcher | Constructs isolated links, starts and stops VMs and reopens a selected member |

Network interfaces enforce a simple topology. Station traffic reaches
Core on 10.77.0.1, port 8443. The field segment uses a second Core
interface at 10.78.0.1. A station has no field NIC. Core translates
validated reports into application state and specific authorized
requests into field operations. It never offers a general packet relay.

The server console is local and aggregate. A workstation has to
authenticate before it receives its operational pages. The launcher
can stop either deployment without terminating the other. All durable
writes belong to separate virtual data volumes. The boot images remain
reproducible across independent builds.

# 3  Boot and kernel architecture

OVMF starts the EFI loader from the boot disk. Limine passes the role,
memory map, framebuffer and initial archive to the kernel. The role
chooses the application after platform initialization and the common
checks. Unknown roles fail closed. The boot panel reports actual state,
including the controlled faults exercised during isolation checks.

![A workstation reaches the foundation checks](evidence/m7/boot.png)

The monolithic Ring 0 kernel initializes the processor tables, interrupt
entry points, allocator and drivers. The early display and serial log
remain available before a user interface exists. The kernel validates
the initial archive, mounts the data volume when available, loads
allowlisted ELF programs and enters Ring 3.

The boundary is visible in the code [2]. Assembly saves execution
state. The syscall handler checks arguments, grants and addresses.
The kernel can change mappings and program devices. A user program
cannot issue a privileged instruction safely. The negative tests
terminate a faulting worker while permitting peer tasks to continue.
A driver defect remains a kernel-wide risk because drivers share
Ring 0.

# 4  Processes, scheduling and memory

## Processes and threads

A process owns an address space, descriptors and capabilities. A thread
provides a runnable context with saved registers and a stack. The
implementation bounds the process table at 16 slots and the thread
pool at 32 entries, including system work. On exit the kernel releases
owned resources and makes completion observable. Floating-point state
is saved and restored during switches so the SSE2 rasterizer can run
without corrupting another worker's calculations.

The production scheduler uses four multilevel feedback queues. Work
runs in FIFO order within a level for budgets of 1, 2, 4 and 8 ticks.
Exhausting the budget moves a worker down. A boost every 64 ticks
reduces prolonged waiting. A waking higher-priority task can preempt
lower-level work. Section 12 compares this policy with two controls.

## Address translation and memory reuse

The physical allocator tracks available frames below 4 GiB. Four-level
paging translates user and kernel addresses with separate permissions.
Per-process mappings let two users of the same virtual address refer to
different storage. The kernel heap reuses freed blocks. The interface
reserves its bounded user memory through the growth syscall. Static
program data, user break allocation and total host resident memory
measure different quantities.

## Interrupts and synchronization

The IOAPIC routes the periodic timer to vector 32. The handler
acknowledges the interrupt and may dispatch another saved frame.
The nominal tick period is two milliseconds. Long interrupt masking
can lose ticks. This is why the reliability test uses the host
monotonic clock.

Local channels and shared mappings support interprocess communication.
Boot probes exchange 1,024 messages. Wait keys, conditions, semaphores
and reader/writer locks coordinate shared work. A controlled lost
update demonstrates why the protected counter needs synchronization.
This experiment runs on one virtual CPU per guest.

# 5  Devices, filesystems and recovery

## Device management

The keyboard and pointer drivers produce input events. VMMouse supplies
absolute coordinates for integrated GTK input. The fallback PS/2 device
reports relative movement. VirtIO block and network drivers exchange
descriptors with the virtual devices. The framebuffer presents the
surface composed by a guest process. The QEMU monitor can inspect
the result without generating the interface.

## Two layers of persistence

The initial USTAR archive supplies the boot programs. The virtual
filesystem routes writes to MallFS v2. A bounded redo journal records
updates before home blocks are installed. Recovery verifies integrity
and applies committed work after a power interruption. A failed media
read must not trigger an automatic format.

MallDB adds an ordered chain of 256-byte records. On startup Core
validates the chain and rebuilds service state before enabling its
listener. This separates the integrity of a filesystem update from the
meaning of an account, command or inventory transaction. A damaged
application record can therefore be refused even on readable media.

A deployment migration requires a complete offline backup of disks,
certificates, enrollment and configuration together. The schema 2
upgrade appends catalog and inventory records while retaining the
previous byte prefix. A prior binary must refuse the upgraded data.
A backup must cover every member of a deployment.

## Failure behavior

The recovery suite interrupts writes at the journal boundary, corrupts
disposable records, injects read errors and fills available storage.
The tests require replay of committed data or controlled rejection.
A full audit volume prevents an action that could not be recorded.
Local integrity checks cannot prove that a trusted host has never
replaced an entire disk with an older valid copy.

# 6  Networking and authentication

VirtIO Ethernet and lwIP provide the guest IPv4 and TCP path. The
kernel presents owned sockets to Ring 3. A station first establishes
mutual TLS. Core checks the authenticated leaf against enrollment and
the node in HELLO. A second active connection claiming the same
member is refused. Revoking an existing member invalidates its access.

![A verified workstation connection before user authentication](evidence/m7/login.png)

The station identity and user account serve different purposes. Core
checks the submitted password using Argon2id with a 16-byte per-account
salt, 19,456 KiB of memory, two passes and one lane. Failed attempts
are recorded. The third failure initiates a 30-second lockout. A
successful login creates a 256-bit token bound to the connection.
Normal idle and absolute limits are 300 and 1,800 guest seconds.
A heartbeat can report a real button or keyboard action. A background
refresh alone cannot keep the user's idle timer alive.

Previously, a workstation could discard a valid session after seven
seconds without reading its queued reply. Core allowed a twelve-second
gap. A controlled 8.8-second pause of Core caused five logouts on M7.
The corrected client drains replies first. At four seconds it labels
the screen stale and cancels pending confirmations. At seven seconds
it reports reconnection. Resumption requires a fresh correlated probe
on the same authenticated connection and a state refresh. All five
stations recovered in the repeat trial. The client never automatically
replays an uncertain command. A broken stream requires sign-in.

MallProto uses a 24-byte header with length, version, type, stream
sequence and correlation identifier. Exact length and ordering checks
precede dispatch. The stream number belongs to one connection. The
persistent event number supports incremental synchronization after
a new connection. The tests exercise both replay and new snapshots
when the active window has rolled over.

# 7  Core authority and the field gateway

## From a request to an outcome

An operator selects a device. The workstation shows a review dialog.
Core looks up the authenticated role, validates the operation, checks
the target against the sealed catalog and compares the expected state
version. Freshness, equipment type, operable flags and pending work
constrain dispatch. A stale screen cannot authorize a repeated action.
A request and its eventual outcome occupy distinct audit records.
A controller timeout leaves uncertainty, so automatic retry could
duplicate an action.

The simulator uses a separate authenticated and sequenced stream.
There are 24 moving synthetic camera patterns, 28 ordinary staff doors,
eight meters, eight lighting controllers and eight PA zones. The gateway
tracks availability and correlates faults. Repeated reports for an
open condition retain the same incident identity. Restoring a signal
and acknowledging a case serve different purposes.

## Roles and privacy

| Role | Representative grant |
|---|---|
| Administrator | Configuration, enrollment, audit, operations and confirmed synthetic still export |
| Manager | Operational overview, directory, PA and incidents |
| Security | Camera viewing, staff doors, security incidents and PA |
| Facilities | Energy, lighting, schedules and scoped facility events |
| Tenant | Assigned shop inventory, movements, alerts and reports |

Core chooses the inventory book using the account's unit. The client
cannot supply another tenant's ownership. The rule applies to queries,
updates, events and report pages. Even a manager receives no stock
grant. Administrative history redacts private details.

Only Administrator and Security can confirm the latest synthetic
24 × 16 still export. The grant records the actor, station, camera
and pixel digest. The kernel reserves the destination for Core. This
is a single replaceable demonstration file.

# 8  A native graphical framework

![Administrator overview drawn by MallShell](evidence/m7/m6-dashboard-admin.png)

MallUI uses a shared palette and consistent hit bounds across all five
roles. The offline font generator produces proportional coverage masks
from Ubuntu Sans [9]. Six faces and 95 printable ASCII glyphs per face
use 452,010 bytes of mask storage. Text measurement, clipping and
caret positions use the same advance values. Forty line symbols cache
20 × 20 masks generated from supersampled paths.

The compositor blends these masks and rounded edges into a backbuffer.
Guest time drives cubic easing for control feedback, transitions and
notifications. Short effects take 110 or 200 ms at nominal tick rate.
Reduced motion resolves transitions directly. Quiet mode leaves a
visible badge. Only non-sensitive display preferences persist locally.

The design prioritizes the task after sign-in. A security user sees
camera and incident controls. A tenant sees private inventory. Core's
permission decisions constrain both paths. A menu cannot grant
additional access. The automated test changes from an administrator
to a tenant in the same process and exercises the former camera
coordinates again.

# 9  Rendering and selecting a location

![A shop selected on the isolated ground floor](evidence/m7/twin/shop.png)

Each authorized floor, zone, unit or device retains its plan ID. The
complete view builds 434 solids. Width, depth and position come from
the 700 × 400 plan. Height depends on the floor's ordinal and the
current interpolated separation. A marker and its supporting slab
therefore move together.

The renderer transforms each vertex onto the camera's right, vertical
and viewing axes. It subtracts the viewing component from a distance
of 1,250. Clipping against a near distance of 64 precedes perspective
division. A camera-space point at distance d receives lateral scale
f/d, where f is focal length. Orthographic mode holds scale constant.

Signed edge tests decide triangle coverage at pixel centers. Back-face
culling avoids hidden windings. A winning depth sample writes colour
and identifier together. A pointer click retrieves the ID of the
visible surface. A drag crossing the motion threshold changes the
camera. A pick cannot directly operate equipment.

The 726 × 410 viewport reserves 3,575,808 page-rounded bytes for
colour, depth and identifiers. It reuses the buffer and skips unchanged
geometry. Failure to reserve the whole region leaves the 2D map usable.
During motion, Balanced can halve both dimensions when raster work
overruns its budget. Performance starts with this reduction and omits
fine trim. The renderer scales picking coordinates with the viewport,
returns to native resolution at rest and updates only the moving
region during an ordinary orbit. Quality favors full resolution.

# 10  Operational workflows

![A camera fault on the interactive model](evidence/m7/twin/incident.png)

Security can select a synthetic feed, open the corresponding case,
inspect the map and request an ordinary staff-door operation. A second
authorized station receives the change. A lost feed visibly changes
the tile and marker. Restoring the feed permits subsequent resolution.

Facilities can inspect instantaneous demand, measured energy history
and warning bands. The demand overlay uses configured meter limits.
The lighting overlay shows confirmed brightness. A UTC weekly rule
has two daily edges on selected days. A manual change holds the rule
until the user resumes it or edits the schedule.

Manager and other authorized roles can preview a PA template and follow
its simulated progress. A tenant can adjust quantities, follow a
low-stock transition and inspect movement history. Stock versions
protect competing updates. Report visibility follows the authenticated
account. All of these views use Core state.

A closed workstation loses its connection. The launcher keeps the
other processes and the simulator alive. Relaunch uses the same identity
and volume and requires a fresh sign-in. Closing Core stops its group.

# 11  Implementation and evaluation method

The team preserved the M6 baseline and its launch and recovery behavior
before changing the guest. The M7 work proceeded through display assets,
native controls, scene math, integration, management features and
instrumentation. Each subsystem had an observable criterion. A camera
pick, for example, had to produce the expected ID, live tile and scoped
fault without sending an actuator command.

## Controls and evidence

The final evaluation used separate build trees and independent X
displays for KVM and TCG. Build flags kept warnings fatal. Host C tests
used address and undefined-behavior sanitizers on shared code. Guest
tests verified actual execution, including negative and exhausted
resource cases. QEMU framebuffer captures and serial markers checked
visible behavior and the underlying event. The active WSLg check
identified each mapped GTK window by PID and title. Automated pointer
and keyboard tests used isolated Xvfb displays. The separate interactive
study launched all six real GTK guests on WSLg and directed input to
their QEMU monitor sockets. This exercised the guest input paths while
leaving the user's Windows pointer alone.

Each accelerator completed 22 stages. These included the M1–M6
regressions, scheduler stress, profile copies, typed login denials,
network isolation, fault recovery, graphical control checks, measured
orbits and repeated sessions. After stress the runner compared the
normal artifacts against the pre-stress hashes. Two additional clean
builds and an archive rebuild matched after the endurance run.

## Live desktop acceptance

A separate TCG desktop trial kept five issued roles signed in for
1,800.064 host seconds on stopped-profile copies. All 32 cycles and
64 commands completed without a stale login or dropped input.
A KVM trial reached normal absolute expiry just before the final
host-clock check. All five TLS links remained online. The policy
uses guest ticks. A second KVM workload completed 236 commands in
118 cycles before the same expiry. In a separate control, fresh KVM
test identities with a one-hour absolute limit and five-minute idle
limit stayed signed in for 1,800.049 host seconds. The full desktop
result with the issued policy is from TCG.

## I/O and connection latency

The manual failure left a gap of roughly 39.5 billion cycles in the
Core serial trace, followed by 15 records of lag. The original host
trigger remains unknown. In a separate trial a single audit write
consumed 1.72 billion cycles while only one timer tick was counted.
Storage operations can mask interrupts. The host also showed slow disk
flushes. Core now places up to 16 disjoint transitions in one atomic
journal transaction. Each record retains its order and hash. Publication
waits for durable storage. Prolonged storage faults can still stop service.

## Corrections during evaluation

A prior migration fixture assumed that an existing six-VM profile
was still on the old schema. The corrected test verifies downgrade
refusal on that copy and exercises migration on separate media. A
short endurance rehearsal also treated the deliberate disconnect as
unexpected. Its replacement requires exactly the stale, offline and
online sequence for WS-06 and rejects unrelated failures. A separate
mutation test rejected 31 invalid traces. Neither rehearsal was used
as a duration result.

# 12  Scheduler comparison

The comparison used three boot-selected kernel policies. Each policy ran
three fresh boots per accelerator, each with three batches of six actual
threads. The resulting 324 job executions used the same kernel timing
path. CPU jobs consumed fixed tick budgets. Periodic jobs slept between
bursts. The mixed batch combined long and short CPU work, delayed I/O-like
work and priority-sensitive requests. Timed sleeps model waiting and do
not measure a disk transfer.

## Mixed batch means under KVM

| Metric | FCFS | RR | MLFQ |
|---|---:|---:|---:|
| Ready wait, ms | 377.3 | 164.8 | 122.3 |
| Turnaround, ms | 537.0 | 324.4 | 282.0 |
| First response, ms | 375.7 | 17.7 | 10.3 |
| Jobs per second | 9.1 | 10.7 | 10.7 |
| Busy CPU, percent | 85.1 | 100 | 100 |
| Context switches | 48 | 80 | 95 |
| Normalized Jain index | 0.572 | 0.928 | 0.863 |
| Maximum ready gap, ms | 498 | 30 | 28 |

FCFS finishes ready work in arrival order until it blocks. In this
mixed batch, early long jobs delayed the interactive requests. A
four-tick RR quantum shortened first response. MLFQ improved initial
response further with more context switches. RR gave more equal
normalized completion speeds. For equal CPU jobs FCFS used only
seven switches against 115 for MLFQ. The periodic workload gave
identical mean turnaround for RR and FCFS.

All workers completed. No mixed RR or MLFQ worker waited continuously
for more than 128 ticks. This finite sample cannot prove starvation
freedom. TCG reproduced the first-response means. Its mixed RR wait was
164.3 ms and its normalized Jain index was 0.927.
The full workload definitions, fairness formula, charts and trial
files are in SCHEDULER.md [4].

# 13  Graphical performance and resources

![Demand overlay during an injected peak](evidence/m7/twin/peak.png)

## Measured orbit rates

| Workload | KVM FPS | TCG FPS |
|---|---:|---:|
| One workstation | 31.88 | 30.07 |
| Two, Balanced | 31.72–31.78 | 29.99–30.07 |
| Two, Performance | 31.63–31.87 | 30.22–30.31 |

The single-station costs were 31.4 and 33.3 host ms per frame.
Serial markers delimit dynamic redraws. Balanced met the approximate
30 FPS target on KVM. TCG also approached that rate with adaptive
motion resolution. These rates measure redraw throughput. The demonstration
capture samples at 10 Hz independently.

The median interval from input injection to a matching page title was
37.0 ms on KVM and 98.5 ms on TCG. M7 measured 37.7 and 59.1 ms.
The TCG title test took longer despite higher orbit throughput. The
cause remains uncertain under concurrent host workloads. Six sessions and eighteen
3D cycles per accelerator reused the same allocation, with no drift
in the sampled heap, free pages, sockets or descriptors.

## Simultaneous WSLg views

A paired experiment on a 20-thread host with 7,749 MiB available to WSL
used the same five roles, device history and memory-backed copies.
Two moving views averaged 28.32 FPS each on instrumented M7 and 29.88
on Balanced. Mean guest paint time fell from 24.16 to 19.12 ms.
Active WSL CPU fell from 17.02% to 15.17% and summed QEMU resident
memory from 2,081 to 1,379 MiB. The median heartbeat round trip stayed
at 12 ms. Median login rose from 2.065 to 2.399 seconds in this pair.
The results describe these runs. Different host loads can change them.

# 14  Continuous reliability and security

![Core counters after the KVM exercise](evidence/m71/soak-core.png)

Each deployment began its timer with five signed-in workstations and
76 live devices. Operations included inventory changes, reports, scheduled
lighting, commands, announcements, camera export and fault recovery.
After the first sample the driver replaced WS-06 once. All peers
continued. The fixture extended the idle and absolute limits for this
experiment. Normal expiration was tested separately.

| Measurement | KVM | TCG |
|---|---:|---:|
| Continuous host seconds | 3614.855 | 3615.003 |
| New field reports | 546162 | 546162 |
| Camera loss and orbit cycles | 61 | 61 |
| Confirmed commands | 26 | 26 |
| Median delivery, ms | 28.91 | 99.24 |
| Replay prefix, records | 888 | 881 |

The live counters include startup. The table reports field deltas.
The host UTC interval exceeded the monotonic interval by about 145
seconds. The shorter monotonic measurement governs the result.
Neither run recorded a failed command, dropped input, unexpected
outage or service crash. A new Core boot validated both audit prefixes.

# 15  Discussion and conclusion

## What the tests establish

The tests exercised denied role and cross-unit operations, revoked
stations, unauthorized event subscriptions, expired sessions and
malformed protocol input. The field tests refused wrong-interface
connections, invalid identities, duplicate commands and protected
targets. A simulated failure remained observable to eligible roles.
The export test matched the saved pixels to the audited grant. These
are specific guarantees under an explicit trusted-host model.

A second form of evidence comes from persistence. Both hour-long
deployments preserved their complete pre-restart record sequences.
The deliberate WS-06 disconnect explains the sole stale interval in
each run. All later sampled physical-page counts remained constant
after the first scene reservation. The measurements support stability
for this workload and duration. Longer use will consume additional
persistent storage because audit records accumulate.

## Limits and future work

The project targets QEMU and one virtual CPU per guest. The interface
uses ASCII and a scaled logical layout. TCG can fall below interactive
frame-rate targets. Measurements share host resources and include
polling overhead. Device telemetry is synthetic. PA has no audio output.
There is no external Modbus integration or real-world actuation.

The 360 ten-second energy buckets cover roughly an hour. Missing intervals
and the latest unflushed bucket limit interpretation. Complete daily and
monthly accounts require archival and explicit gap handling. A private
CSV export facility would need storage separated across workstation
logins. Additional work should address retention, credential rotation,
longer endurance, multicore behavior and independent review.

## Conclusion

The project links a native x86-64 kernel to a measurable operational
workload. One location ID connects the plan, rendered fragment, event
stream and durable audit history. A user can follow that ID across
machines and after recovery. That continuity is the central result
of the demonstration.

# References and replication

1. MallOS project proposal. See docs/PROJECT_SPEC.md.
2. MallOS guest source, revision b4be6f2. See kernel/boot.c,
   kernel/task.c, kernel/virtual.c, kernel/mallfs2.c, kernel/syscall.c,
   kernel/ipc.c and kernel/sync.c. The implementation matrix is
   docs/OS_CONCEPTS.md.
3. MallOS user services and rendering, same revision. See user/core.c,
   user/gateway.c, user/client.c, user/center.c, user/twin.h,
   user/raster.c, docs/MALLPROTO.md and docs/RENDERER.md.
4. MallOS scheduler experiments. See scripts/scheduler_lab.py,
   docs/SCHEDULER.md and the JSON and SVG files under docs/evidence/m7.
5. MallOS verification, 29 December 2026. See docs/TEST_REPORT.md,
   docs/SECURITY.md, docs/RELIABILITY.md, the two JSONL traces and
   performance.json. All figures are captured QEMU guest output.
6. Limine Bootloader, version 8.7.0. Project pin, header and license
   in vendor/limine.
7. lwIP, stable release 2.2.1. Pinned source, checksum and license
   in vendor/lwip.
8. BearSSL 0.6 and Monocypher 4.0.2. Pinned source packages and
   licenses in vendor/crypto.
9. Ubuntu Sans derivative masks. See assets/font-license,
   scripts/font.py and docs/MALLUI.md.

## Reproduction

Use the source archive and REVISION supplied with this report. Follow
ENVIRONMENT.md and docs/RELEASE.md. Run the acceptance driver and
continuous test separately for each accelerator. Use docs/DEMO.md
for the short and extended live sequences. The recording contains
actual post-login workstation frames with a separate timing file.
