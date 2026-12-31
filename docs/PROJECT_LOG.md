# MallOS project log

## 2026-12-19 · M1 first boot

Built the shared kernel and two UEFI images specified in sections 10.1,
10.2 and 19 of the [project specification](PROJECT_SPEC.md). Vendored the
Limine v8.7.0 binary release and matching header. The [README](../README.md)
documents the boot interface and how to reproduce the checks.

A clean `make -j4 test` passed under TCG in the sandbox. The same images
also passed on the WSL2 host with KVM and `-cpu host`. Each cell records
one host wall-clock measurement from launching QEMU to detecting the
terminal serial marker, including firmware, the Limine menu and up to
50 ms of polling delay under normal scheduling.

| Image | Expected result | TCG | KVM |
| --- | --- | ---: | ---: |
| Server | Server banner and completed boot | 3.01 s | 2.51 s |
| Workstation | Workstation banner and completed boot | 2.96 s | 2.46 s |
| Invalid role | Diagnostic panic and halt | 3.06 s | 2.46 s |

The tests checked serial output and framebuffer pixels for all six boots.
The framebuffer check caught a malformed W during development, which was
corrected before these runs. Attaching the disk read-only through virtio
avoids QEMU's snapshot writes to the sandbox's read-only `/var/tmp`.

M1 ends at a halted kernel. T-01 and NFR-01 require a login prompt, so
both remain open. M2 covers interrupts, memory management, threads,
scheduling, system calls and the first user process. The GitHub Actions
workflow has only been exercised through its local build and test commands.

## 2026-12-19 · Engineering protocol and M1 regression check

Added the [repository engineering protocol](../AGENTS.md). The implementation
matches the `v0.1.0-m1` tag at `ffe8190`. A forced rebuild with
`make -B -j4 test` verified the Limine checksums and passed all three
serial and framebuffer checks under TCG. The same images passed all three
checks under KVM with `-cpu host`. Both normal roles completed first boot
and the invalid role triggered the expected panic. The kernel extracted
from each image matched the rebuilt ELF byte for byte.

M2 remains unstarted pending explicit user authorization.

## M2 implementation checkpoints

Each checkpoint runs `make -s -j4 test ACCEL=tcg` including earlier checks.

- Install GDT, TSS and IDT and verify PIT interrupts via MADT and APIC. TCG suite passed on both roles and the invalid-role regression.
- Allocate only whole usable frames and test three full exhaustion cycles. TCG suite passed on both roles and the invalid-role regression.
- Own four-level roots and verify translation, invalidation and supervisor write faults. TCG suite passed on both roles and the invalid-role regression.
- Map a coalescing kernel heap and verify 8192 allocations and full recovery. TCG suite passed on both roles and the invalid-role regression.
- Switch interrupt frames and x87/SSE state across independent kernel stacks. TCG suite passed on both roles and the invalid-role regression.
- Preempt on IRQ0 with four FIFO priority levels, timed wakeups and periodic boosts. TCG suite passed on both roles and the invalid-role regression.
- Track process ownership, parent permissions, lifecycle and bounded collection. TCG suite passed on both roles and the invalid-role regression.
- Verify CR3 isolation and validate user copies page by page. TCG suite passed on both roles and the invalid-role regression.
- Enter Ring 3 on private stacks and contain invalid and privileged instructions. TCG suite passed on both roles and the invalid-role regression.
- Dispatch validated Ring 3 system calls with capability checks and per-thread RSP0. TCG suite passed on both roles and the invalid-role regression.
- Load embedded ELF64 init, workers and fault probes with child control calls. TCG suite passed on both roles and the invalid-role regression.
- Report live scheduler, memory and interrupt state and verify serial and framebuffer snapshots. TCG suite passed on both roles and the invalid-role regression.
- Exercise long MLFQ runs, resource exhaustion and per-process preemption on reproducible images. TCG suite passed on both roles and the invalid-role regression.

## 2026-12-19 · M2 integration

The user authorized M2 on `feature/kernel-core`. The verified code is
at `9fed85c`. Both roles and the deliberately invalid image passed
the M1 and M2 regression suite on TCG and host KVM. Extended MLFQ
tests passed on both accelerators. Two clean builds reproduced the
kernel, all user ELFs and all disks byte for byte in this checkout.

The first scheduler timeout was traced to the bootstrap thread's initial
priority. The [test report](TEST_REPORT.md) records the correction,
commands and evidence. [Architecture](ARCHITECTURE.md) describes the
supervisor mapping window needed before physical allocation, and the
[ABI](SYSCALLS.md) describes the embedded programs' kernel interface.
Review [limits](KNOWN_ISSUES.md) and [next steps](NEXT_STEPS.md).
M3 and merging to main remain unauthorized.

## M3 on feature/userland-gui

Started from clean main 955d5b4 with explicit M3 authorization. Forced
TCG rebuild and M1/M2 regressions passed (server 6.18 s, workstation
6.13 s, expected panic 3.12 s). The same images passed host KVM
(5.37, 5.42 and 2.56 s). This includes both workers' preemptions,
private memory, four page faults, syscall validation and display glyphs.
Checkpoint notes below include both normal role boots under TCG unless specified.

- Register devices, dispatch ISA IRQs and check invalid operations. Regression suite passed.

- Decode PS2 IRQ1 input, bound overflow and verify Ring 3 modifier and release events. Regression suite passed.

- Route IRQ12 and verify synchronized mouse movement, clipping and three buttons during typing. Regression suite passed.

- Discover transitional virtio-blk and validate DMA, flush and sector limits on disposable media. Regression suite passed.

- Mount device listings and verify process-owned VFS descriptors, copies, denial and exhaustion. Regression suite passed.

- Boot deterministic checked USTAR modules and load isolated ELFs through the VFS. Regression suite passed.

- Persist MallFS inodes through a flushed redo log and verify reboot, power loss and corruption. Regression suite passed.

- Link freestanding application startup, bounded formatting, file, configuration and event APIs. Regression suite passed.

- Exercise IRQ-safe spinlocks, sleeping locks, semaphores, conditions and rank checks under MLFQ. Regression suite passed.

- Exchange 1024 ordered messages, pipe bytes, flags and a protected shared frame across Ring 3 peers. Regression suite passed.

- Present clipped Ring 3 surfaces with licensed glyph masks and verify repeated QEMU pixel updates. Regression suite passed.

- Compose MallUI controls and verify focus, disabled navigation, masking and pointer activation. Regression suite passed.

- Launch native workstation MallShell and verify masked entry and honest M4 response on click. Regression suite passed.

- Report live application, driver, mount, IPC, synchronization and display counters. Regression suite passed.

- Assert real QEMU focus, masked pixels, field edits, repeated validation and steady resource use. Regression suite passed.

The first workstation click test left literal newline escapes on the QEMU
monitor command line. Monitor output identified the harness error.
After sending actual line terminators, Ring 3 reported the unavailable
response and framebuffer captures showed the cleared password field.
The expanded test recorded 110 key events, eight pointer events, zero
drops and 190 paints under TCG with stable heap and free frames.
Storage review added directory parent IDs and bounded cycle detection.
A recovery run remounted /data/config/state and verified its bytes after
redo generation 19. Creating an extra file at eight allocated inodes
returned FULL. Deleting the nonempty directory returned BUSY.

- Persist nested MallFS directories and verify namespace and inode limits through recovery. Regression suite passed.

- Reject corrupted boot modules and verify QEMU block read errors leave media untouched. Regression suite passed.

## M3 integration and fairness correction

During integration the extended KVM probe stopped at the existing M2
fair-share assertion after the first two workers consumed 4,508 and
4,498 ticks. The other two roles passed. The 64-tick boost discarded
partial quanta and could put the same under-served worker at the back
of successive merged queues. The merge now includes the interrupted
worker and sorts by CPU service since the previous boost with FIFO ties.
MLFQ levels, quanta, boost interval and acceptance bounds are unchanged.
All three service counts now print before the assertion. The previously
failing parallel KVM workload passed with 4,004, 4,002 and 3,994 ticks.
The parallel TCG stress suite also passed after the correction.

Review also removed a fixed station-name assertion, tested an empty pipe
during writer exit and made the split queue layout explicit. Two clean
builds matched all twelve hashes. Every EFI disk contained the expected
kernel and USTAR module. See TEST_REPORT.md for reproducible checks.

## Verified M3 checkpoint

Code checkpoint 10e489a passed clean TCG and host KVM normal, input,
graphics, storage, recovery and negative boots. The workstation reached
native login in 7.03 s on TCG and 5.98 s on KVM. The application has
no centralized authentication or network service yet. The next explicit
authorization is for M4. Main is unchanged. Keep the project-wide
one-hour reliability soak on the final testing list.

## M4 baseline · 2026-12-19

Started feature/network-authentication from clean 6ae71f7, identical to
feature/userland-gui and the peeled v0.3.0-m3 tag. Forced rebuild of
the two roles and both test images matched the four published M3 hashes.
TCG passed recovery, negative and test. Normal boots reached the core
marker in 7.65 and 7.40 seconds, with login at 7.96 seconds. Invalid role
halted as expected. The probe passed in 8.96 seconds. The existing
disks/workstation.raw is outside the test set.

Host KVM passed the same three targets. Server 6.44 s, workstation
6.34 s, login 6.84 s, invalid 3.47 s, probe 7.55 s. Both accelerators
verified framebuffer pixels, 110 key and eight pointer events, editing,
masking, 190 paints, MLFQ, fault containment, locked increments, 1,024
IPC messages, reboot persistence, kill after flush, replay, rejected
corruption and block error without modification.

### MallFS v2

Expanded the VFS, added capacity and seek calls, staged FAT and inode
updates and verified copy migration, exhaustion, corruption and replay
in QEMU TCG alongside all M3 regression targets. The first migration
probe used strcmp on a four-byte nonterminated payload after reusing
a buffer. Exit status 92 identified the failing check. Comparing all
four bytes directly fixed the test. See TEST_REPORT.md and ARCHITECTURE.md.
Host KVM also passed storage, recovery, negative and test with login at 6.03 s.

### VirtIO Ethernet

Shared the root-bus PCI and DMA helpers, added polling RX/TX in slot 6
and a private inherited-socket relay. The raw two-guest test passed
under both accelerators, including link toggling and oversize injection.
TCG storage, negative, recovery and test passed with the driver changes.
Next integrate lwIP and verify loss recovery before exposing sockets.

### lwIP

Pinned the upstream release and added the NO_SYS IPv4 port. A generic
Make pattern initially attempted to rebuild dependency files as source.
Restricting it to the declared objects fixed that. The port supplies
the freestanding include surface and PIT sys_now. Both TCG and KVM
passed transport including forced loss. TCG passed storage, recovery,
negative, test and ethernet. Next expose process-owned TCP endpoints.

### Ring 3 sockets

Added calls 33–42, a scheduler-driven poll thread, per-process stream
ownership and capability tests. Two-VM sockets passed on TCG and KVM,
alongside KVM transport and ethernet and TCG recovery, negative, storage
and test. Next verify three simultaneous clients and isolated media.

### Isolated LAN

Verified three simultaneous Ring 3 peers against one listener on both
accelerators, with independent writable media, role selection, MAC,
address, log and monitor. TCG also passed all earlier network targets,
storage, recovery, negative and test. Next verify cryptographic library
ports, entropy and time in the guests before starting TLS.

### Cryptographic platform

Built the upstream BearSSL and Monocypher sources freestanding and
verified the guest crypto probe on TCG and KVM. TCG also passed test,
storage, recovery, negative, cluster, sockets, ethernet and transport.
Next implement mutual TLS and explicit per-node certificate provisioning.

### Mutual TLS integration

The first ciphertext test timed out because the test harness computed
the final odd TCP byte in the low half of a checksum word. Padding the
TCP checksum input with a zero byte allowed the changed ciphertext to
reach TLS, which rejected it with error 7. No validation was bypassed.
A concurrent storage probe failed its first 4,093-byte write after
roughly 4.24 billion elapsed TSC cycles. The previous timeout was one
billion cycles. Host scheduling delay was suspected but the old code
did not log the exact failure. The driver now rechecks completion,
logs status and timeout details and allows up to 12 billion cycles.
The same parallel workload passed that write on rerun.
KVM passed all seven TLS cases with the same rejection codes. TCG passed recovery, storage, negative, test, cluster, sockets and crypto.

### MallProto

The first TCG protocol probe passed but the parallel TLS regression
caught a client exit at the extra poll after the final response.
An already delivered close_notify made this poll report closed. The
reader now drains buffered bytes before polling for more data. The probe
explicitly verifies a clean TLS close and both process exit statuses.
The repeated TCG test passed with all rejection cases, plus sanitized
host mutation tests, sockets and crypto.

### Core Server listener

The server now starts a real Ring 3 listener when a NIC is attached.
Both accelerators passed the three-client core target. TCG boot, storage,
fault and protocol regressions passed. Next add the protected persistent
registry and accounts before implementing authentication and authorization.

### MallDB

Added a protected append-only typed store and offline hashed account
bootstrap. The first blkdebug injection triggered a sector-zero read
instead of a home write (one successful read, zero writes). Specifying
iotype=write isolated the commit window. The database and earlier TCG
suites passed. Next verify user sign-in against these records.

### Centralized authentication

The server verifies provisioned accounts with guest Argon2id and
persists failed attempts and lockout with a single journalled append.
Simultaneous TCG and KVM database tests initially shared a live log.
The mixed log showed generation zero and a replay count of 13 in the
same boot. Moved live logs to the per-test private directory. Save only
the serial and reset evidence under build/<accelerator> after shutdown.
No monitor key injection is copied to reports.

### Role enforcement

TCG roles passed with all five clients and 120 module checks. Review
separated energy reporting from change authority. The stricter rerun
passed alongside auth and protocol. Permission denials are recorded.
Next exercise administrative changes and durable workstation revocation.

### Workstation registry

Applied durable administrator enrollment changes to the TLS trust list.
TCG registry passed across three boots, including live disconnection,
with auth, roles and core regressions. Next stress session lifetimes
and presence.
TCG sessions and auth passed, including five fresh TLS reconnects and idle expiry. Next exercise link interruption and presence.
TCG presence, sessions and core passed. Next add subscriptions and authorized replay over the committed record stream.
TCG and KVM event subscriptions, replay and history rollover passed. Next expose protected audit reads.
Verified redacted administrator reads, denial records, durable chain and full-disk refusal on TCG. Next integrate native MallShell.

KVM verified native MallShell, five roles, enrollment errors, disconnect,
replay, expiration and logout. TCG standalone regression passed after
the warning indicator fix. The client and role views share one tested
login transition. Next add the networked Core status display.
TCG graphical tests passed end to end with the native server console and protected kernel counters. Next verify the persistent LAN launcher and full suites.

### Integrated launcher and regression recovery

The persistent launcher passed two independent boot cycles with four
guests each. The second launch attempt during each run was refused.
The test confirmed all child PIDs exited, separate disks remained and
the previous audit prefix survived. Added bounded grouped tests to
Make. Separate suites started together had overloaded the host. The
logs showed simultaneous VirtIO status type 4 flush timeouts on the
storage probe and three servers. The resulting unavailable reply broke
the test client's expected HELLO rejection. Preserved all assertions
and the kernel timeout. Limited parallel test groups and TLS workers
and registered all LAN shutdown callbacks with an ExitStack. Reran the
original storage, Ethernet and service cases in the bounded groups.

NASM 2.x embedded the checkout directory in DW_AT_comp_dir despite
--reproducible. Retained the local entry.o.debug for assembly debugging
and removed that object's debug sections from the linked image. Clang
records a relative compilation directory. The current kernel, initrd
and both images matched two independent builds in new directories.

### Account revocation review

An account edit cleared the server token but an idle client could keep
displaying its former rights because identified station heartbeats
remain available after logout. The server now clears the subscription
and sends SESSION_END, or disconnects if notification cannot be queued.
TCG phase one exercised concurrent account and station revocation.
The account guest received NO_AUTH, reauthenticated with the new role
and rechecked the old token. A new absolute lifetime test renews idle
time for eight seconds, then requires expiry under the ten-second limit.

### Boot-state timing under KVM

One KVM session client stopped in process_test immediately after SYNC,
before the socket service started. The serial panic was state_of(p) ==
BLOCKED. The old test created a ready child, slept two ticks and assumed
that the child had entered its ten-tick sleep. It had no ordering
guarantee between timer delivery and the first dispatch of the worker.
The revised test uses the existing semaphore implementation and IRQ
exclusion to publish the owner, observe an actual blocked child on the
expected wait queue, then separately start and check the ten-tick timer.
The state, parent, exit status, resource and sixteen-tick completion
assertions remain active. Both TCG and KVM session groups passed after
the correction. The original failure and CPU reset trace were retained
locally as build/kvm/before-process-fix.log and .cpu.

### M4 gate, 20 December 2026

Final guest code 407de79 and launcher 03c73ed passed the applicable
M4 checks in the [test report](TEST_REPORT.md). TCG completed make
regression. KVM completed the equivalent grouped checks with the
documented lifecycle rerun. Both final kernels passed extended
scheduler boots from disposable clean trees. The five-role runs
observed tenant submission to administrator framebuffer capture in
0.54 s on TCG and 0.35 s on KVM. Actual TCG captures are retained
under docs/evidence/m4. The final images matched two independent
clean builds and the extracted boot payloads matched their inputs.
No QEMU process remained after the final runs. Main, M3 and the M3 tag
remain at 6ae71f7. M5 and the one-hour project soak have not started.

### M4 post-verification launch profiles

The lightweight default requests three clients. The original GUI test
issued a separate five-client fixture. A saved three-client deployment
cannot be expanded by changing its launch count. Added an independent
six-guest profile so existing state stays intact. TCG and KVM passed
both launcher sizes and the five-role integration test. Checkpoint
33ab0c7 preserves the original deployment and adds private-five/.

### M4 post-verification pointer and graphical launch, 20 December 2026

The GTK relative mouse reproduced two origins before capture. A 40 by
10 movement retained the initial 240 by 10 separation. The arrow also
clipped to a single pixel at the lower-right corner. Added an optional
Ring 0 VMMouse driver and enabled it on interactive Q35 workstations.
GTK maps the host viewport to the source image. MallOS converts each
absolute sample once and shares that point between drawing and input.
The arrow turns inward at the edges. Click placement and drag selection
use the same glyph advances as the text and password renderers.

The new reverse-selection guest probe initially measured from the
padding beyond the last glyph. Corrected its expected endpoint and
verified both clamping and deletion. The original keyboard, mouse and
PS/2 injection checks remain active. On both accelerators, virtual
desktops verified native and scaled fullscreen accuracy, host pointer
visibility, login and logout boundaries and the explicit fallback.
The real six-window launch delivered five synchronized roles without
a failed login in either run. Temporary accounts and disks were used.
The [test report](TEST_REPORT.md#post-verification-launch-profiles)
includes the results, screenshots and test commands.

Checkpoint 73556f5 passed the complete regression and extended scheduler
tests on TCG and KVM. The normal build matched two clean builds and
both EFI image payloads matched the compiled files. All test VMs and
private display processes exited. The [network guide](NETWORK.md) covers
the next demonstration. M5 and merging to main remain outside this
correction.

### M4 development account provisioning, 20 December 2026

Added an ignored local password input for both profiles, retaining
random credentials on a clean checkout. Sealed databases now support
a host-staged, administrator-confirmed verifier change through the
existing mTLS and audit paths. Ordinary boots cannot apply updates.
Both profiles were updated after disposable trials. The existing
database grew from 147 to 158 records with its entire prefix intact.
The six-guest profile was already issued and awaiting first boot.
No key material, enrollment, workstation disks or disabled credentials
changed. Updated-profile copies passed positive and negative graphical
authentication for all five roles. See the [test evidence](TEST_REPORT.md#development-account-tests)
and [operator instructions](NETWORK.md#development-passwords).
Keep the feature branch isolated. M5 and merging remain unauthorized.

## M5 entry on 20 December 2026

Branched feature/mall-operations from c26ff53. The local main ref
already included M4. Reviewed the proposal, specification, existing
driver, listener, storage, protocol, GUI and test paths. See the
[M5 entry checks](TEST_REPORT.md#m5-entry-checks-on-c26ff53).
Keep M4 launches independent of optional simulator provisioning.
Added a Core-only schema 1 importer with resumable sealed catalog rows. The domain gate and legacy database regression passed on TCG.
Catalog 75607ee followed by isolated eth1 verification. Next authenticate and normalize device reports.
TCG gateway telemetry verified after 3a56c19. Next integrate MallProto and test commands and role scoping.
After gateway 0b48630, verified scoped MallProto operations and direct guest clients. Next connect MallShell.
Verified native client synchronization against Core after 232a901. Next render and exercise the operational screens.
After 8a2db06, exercised the native Command Center in windowed and fullscreen GTK and captured Core counters. Reboot retained command and incident outcomes.
After GUI 0a317dc, verified simulator lifecycle and controls with both profile copies. Run final M5 integration and M1 through M4 regression on both accelerators.

### Final M5 review

Launcher checkpoint 2e088d5 passed the KVM M5 integration suite including
both issued profile snapshots. Review identified two additional items.
Added administrator suspension and resumption of registered anchors
and up to four simultaneous audited camera slots. TCG operations_test
passed five concurrent protocol clients and the expanded GTK test
verified four distinct grid tiles, paging and post-reboot command state.
The additional work used isolated build trees to keep the preceding
regression images unchanged. Verification continues with the same
sources on both accelerators.

### M5 validation on 20 December 2026

The final guest revision ee7984a passed the 12,000-tick scheduler
stress, M1 through M4 regressions, account tests, GTK pointer tests
and legacy GTK launcher in separate TCG and KVM trees. Both reproduced
the same kernel, archive and boot disk digests as the working checkout.
Both accelerators passed the M5 integration components. During the KVM
six-VM synchronization run, the host read a partial serial line. The
saved log showed the rest of sequence 192. Checkpoint 2b6e30e waits
for complete lines. Both group sizes passed on both accelerators
after that fix.

The additional load test uses a dedicated X display and verifies
each window's title and process ID before typing. A generic window
search matched a different guest and the PID assertion correctly
stopped the first attempt before credential entry. In a heavily loaded
KVM run the first startup delay for camera 12 predated the test's
deliberate outage. The reader now follows only newly appended transitions
and requires the exact version from Security before inspecting pixels.

All four final load runs passed with only the two deliberately
injected incidents and no reported input loss. Both launcher sizes
preserved the issued audit prefixes. The [test report](TEST_REPORT.md#m5-verification-on-ee7984a)
contains timings, resource samples, screenshots, recovery evidence
and reproduction guidance. Temporary test groups stopped and the
duplicate build trees were removed. No merge or M6 work was performed.

## M6 entry from 0faaa9e

The clean main checkout, feature/mall-operations and v0.5.0-m5 all
resolved to 0faaa9e. Created feature/complete-mall-operations there.
The original DOCX and PROJECT_SPEC sections 12, 13 and 20 govern
authorization, functions and demonstration scope. The M6 assignment
additionally requires independent workstation lifecycle first.

Reproduced the failure on a fresh disposable four-guest GTK group in
Xvfb/Openbox under TCG. All guests were direct children of the Python
launcher. Alt+F4 on the verified WS-02 window caused EOF in LAN.pump.
Unexpected port closure unwound the LAN ExitStack. Its callbacks sent
SIGTERM to the three surviving QEMU children. The launcher exited 1
with no survivors. The database verified at 182 records. Independently,
the launch loop also exits on any zero child status and raises on any
other exit after readiness. There is no external switch process,
shell wait-any or PID file. The relay runs in the launcher and the
simulator is a managed thread. A guest TCP outage alone leaves the
QEMU socketpair and process intact.

Completed M5 baseline on TCG and KVM with the issued-profile test
correction recorded in TEST_REPORT.md. No guest or profile changes.
Next implement independent launcher lifecycle.

The lifecycle regression exposed a boot self-test race on KVM.
roles-check-3 panicked at the boost admission assertion before login.
Its MLFQ service totals were 410/400/394. The earlier test left IRQs
enabled between reading the boost phase and sleeping and between
making each worker runnable and assigning priorities. Either race can
invalidate the workload. The exact interrupt point was not captured.
Mask IRQs in the runner during setup and restore after the sleep.
Idle and worker frames still run with interrupts enabled. Assert an
aligned start, log the observed wait and keep the original 64–66 tick
limit. The direct roles rerun measured 64 ticks in all six guests
on each accelerator. Both 12,000-tick stress runs passed.

## Independent launcher lifecycle

The relay now separates the strict automated test policy from live
deployments. Only the selected station is detached on port loss or
process exit. Restart is serialized on an owner-only local socket
under the same profile lock. Core shutdown asks each child to quit
and falls back to bounded process cleanup. No guest heartbeat or
session changes were required. The default group stop target now
uses the same MALL_DIR override as launch. The five-station launcher
retains FIVE_DIR. See NETWORK.md for restart semantics.

Verified the lifetime failure before the change and exercised the
correction through Openbox window close, including two different
identities, no stations remaining, Core network outage and a complete
relaunch. A first screenshot used a previous two-session sample. The
test now requires new Core statistics after restart. A separate ten-VM
test confirmed that the surviving profile still records new faults.

## Facility catalog and migration

After 24c664c added a v2 plan extension over the exact v1 catalog.
Validated all 24 new locations, adapters and flags before appending.
Passed both accelerators on disposable issued profiles, including
interrupted import and legacy regressions. Existing mall launchers
still select the legacy plan until the gateway is enabled.

## Energy acquisition

Implemented source-epoch and elapsed-time validation, integrated
eight field meters, added bounded energy storage and scoped MallProto
history. Meter plan fields now encode warning and abnormal thresholds.
The schema work used only disposable copies. The v2 test fixture at
0e6c050 had no thresholds and must not be reused as deployed media.
No issued deployment was upgraded.

The first TCG client test assumed every meter had the same number
of updates within an interval. Different parts of a TCP burst can
land on opposite sides of a history write. The test now checks each
integral against its own previous counter and calibrated sample period
and allows only a single interval of difference across the burst.
A later overloaded TCG run exposed a real freshness failure during
authentication. See TEST_REPORT.md for the change and observations.

## M6 controller and schedule service after 374736b

Shared the authenticated command path between simulated doors, lights,
UTC timer edges and PA. Each transition rebuilds from the audit chain.
The first long-running schedule check observed confirmed 63 percent
then lost its session before off. The fixture loop never sent heartbeats.
Corrected the fixture to send authenticated heartbeats during the wait
and retained the Core timeout policy. Retest observed both edges. The
runtime interface, deployment tools and reporting are still pending.

Next verify shop pages for all five roles, restrict contact edits by
account, check manager status and hour changes, stale versions, reboot
and public field redaction. Then verify atomic stock updates by two
sessions plus direct cross-shop requests by a second test tenant.

## M6 directory service after ae94157

Appended resumable per-shop listing records. Verified public contact
data, restricted association fields, editing and replay with all five
roles. No workstation UI changes at this checkpoint. Next integrate
the bounded per-unit inventory projection and test simultaneous
writers, private event delivery and negative direct requests.

## M6 private inventory service after 56f20b6

Implemented stock books, single-record mutations, persisted alert
transitions and filtered event delivery. Both guest accelerators passed
the direct multi-principal test and the subsequent capacity extension.
Rechecked the directory, roles, events and audit regressions. No GUI
claims yet. Next expose the role-scoped operating history needed for
PA and lighting, then wire the native workstation pages.

## M6 operations history after cc5f6f6

Added the shared bounded activity index before the native views so
lighting, PA and operational reports can query the same scoped rows.
Both accelerators passed activity_test and control_test. Next connect
MallShell to the new page types and verify the energy screen with
live and historical simulator readings and actual QEMU input.

## M6 MallShell cache and power view after e03000c

Verified native live load, integrated energy, sampled peak, UTC chart,
meter details and connectivity. Limited older sample reads after
inspection found a new bucket could trigger a full history fetch.
Rechecked GTK on both accelerators. Next wire lighting, rule and
PA forms, verify acknowledgement, playback and schedule execution,
then inventory editing, reports, layers and role dashboards.

## M6 native controllers after 0d06e0b

Initial KVM replay ran the default 75 percent instead of 42 after
the confirmation reset a draft before telemetry arrived. Initial TCG
observed action 11 when submitting a rule between the device update
and its corresponding rule version. Retained the applied slider draft,
disabled rule edits while the version trails the request and waited
for both real workstations to observe each rule transition. Both
accelerators then passed the original command sequence and PA checks.
Next test private tenant forms and movement display with two authorized
sessions and a concurrent non-tenant observer.

## Native shop screens after 8b88e4e

Added listing edits, tenant stock summaries, searchable product table,
category and availability filters, product and quantity forms, archive,
versioned reviews and movement history. Verified four guests on each
accelerator. Next implement scoped reports, test calculations and
filters, then integrate overlay navigation and diagnostics.

## Native reports after 5e9a22d

Operational reports now use authenticated activity, snapshot, inventory
and energy pages. Added shared fixed-point arithmetic tests and GTK
scenarios. Next finish floor layers, role-specific navigation, management
and diagnostics, verify under combined load, then complete final gates.

## M6 layers after bcb1c30

Added scoped map layers, zone pagination, marker health, cross-links,
wheel and keyboard paging. Both first runs scrolled down but failed
Page Up. The keyboard scan filter omitted the extended paging codes.
Added them and reran both graphical tests on both accelerators. Next
integrate role-specific dashboards and the administrative registry.
The full input regression remains part of the final M6 retest.

## Device clock correction after 1441b73

The new administrative read test exposed 53 false stale transitions on
the KVM reboot path. Serial sequence and CPU timestamps traced them
to charging journal write delays to the device batch being processed.
Moved the initial clock baseline to listener readiness and used a single
monotonic cutoff per sweep. Left command and health thresholds intact.
Verified replay and real outages on both accelerators. Next finish
the independently exercised administrative and dashboard checkpoint.

## Role views after 1182c7d

Added per-role overview cards and navigation, scoped reads of the
registry, reauthenticated account and enrollment management and a native
audit reader. Verified on both accelerators. Next measure simultaneous
operations, recovery and Core diagnostics.

## Core diagnostics after c7cd67b

Added live facility and kernel counters, timing and queue observations
and the mixed graphical workload with outage and reboot checks. Both
accelerators passed the six-VM run and make regression. Next exercise
the extended simulator through the normal deployment entry points.

## Extended deployment entry points after d991cc2

Both standard mall launchers now supply the 139-place plan. Added
typed simulator controls and separate M6 test targets. The launcher
test originally checked the last LATE transition after also stopping
the simulator. The KVM log showed meter 116 transitions 424 (late),
427 (offline), 430 (back online) and 486 (a second delay at stream
stop). The test now checks the complete ordered outage on each of
116–118 before the second challenge. Both launch sizes passed on
TCG and KVM and retained the issued audit prefixes. The post-launcher
GTK regression and issued-profile load tests follow.

## Schema 2 profile verification after 0ae1339

Both sizes passed independent closure and restart, zero active
workstations, Core-only shutdown, stop commands, duplicate refusal,
link recovery and audit verification on TCG and KVM. The extended
issued-profile test verified five roles, scoped events, live camera
pixels and zero input drops with 76 endpoints. Refreshed four lifecycle
captures. Kept the observed host contention and retry evidence in
TEST_REPORT.md and the operating limits. All M1–M5 regression targets
passed across the recorded runs. The two clean rebuilds match.

## M6 acceptance on 21 December 2026

The final guest code d991cc2, launcher 0ae1339 and profile checks
dbe9a21 passed the recorded gates on TCG and KVM. Both accelerators
passed the graphical lifecycle and ten-guest deployment isolation tests,
service suites, six native scenes, extended synchronization and mixed
operation with persistent recovery. The extended field group contains
76 devices. Retested account publication, network-only GTK launches,
windowed and fullscreen pointer accuracy and PS/2 capture.

The final [acceptance report](M6_REPORT.md) links the MVD, FR and OS
concept checks, scenarios A–L, resource measurements, 42 framebuffer
captures and operating limits. See TEST_REPORT.md for the individual
runs, failures and completed reruns. No open critical defect was
observed in the tested profiles. Keep deployment data offline during
copy tests. No merge or M7 work. See NEXT_STEPS.md for the boundary.

## M7 entry

Verified the clean M6 tip, main and annotated release target at
972703a. Created feature/final-release without a merge. Built images
and established a repeatable two-node GTK screen latency test on both
accelerators. Retained the three KVM reference screens. See the
[M7 test record](TEST_REPORT.md#m7-entry-at-972703a) and
[recovery tasks](NEXT_STEPS.md).

### Baseline migration fixture after 2a35646

The six-node snapshot already included 594 records with 24 AREA_ADDED
and one AREAS_READY. The test put a v1 manifest beside it and waited
40 seconds for a listener. Serial showed successful replay followed by
MallDB rejection. Core correctly refuses a downgrade in user/mall.c.
The fixture now asserts rejection and unchanged history, boots using
the matching v2 plan and verifies the prefix. A second disposable
six-node group still executes the complete v1 migration, malformed
bindings, interrupted write, byte comparisons, replay and downgrade
checks. KVM passed both paths and the four-node upgrade. No guest
or deployment changes. Continue the other M6 baseline tests and TCG.

### Typography after 10f8a1d

Both complete baselines passed. Integrated the [MallUI design](MALLUI.md)
and offline variable-weight atlas with native wrapping and truncation.
See the [test record](TEST_REPORT.md#typography). Next add the icon set.

### Cache original antialiased icons for native controls

After 1e8f59b, added fourfold supersampled line art. All 40 icons met ink and bounding checks in the guest. TCG make test passed all images and input checks. Next Implement reusable surfaces and animation.

### Blend rounded surfaces and add native controls and clock-based easing

After f7dcfe0 the exact edited/typed comparison caught accumulated corner alpha. Restoring the parent before each form paint fixed it. All four TCG make test boots passed, including guest blend, toggle, slider, dialog, time and reduced motion assertions. Next Redesign the boot splash.

### Present actual kernel stages and an indeterminate boot scanner

After cb82082, TCG make test and negative passed, including both serial roles, framebuffer glyphs, invalid role, corrupt initrd and injected read failure. Captured docs/evidence/m7/boot.png. The wordmark comes from the bundled title face. Scheduler policy is unchanged. Next Redesign the login.

### Draw the native ribbon login with momentary password visibility

After 6387a28, updated two positional samples for the new background and mark. Added a held-eye and remask check using dummy input. TCG test, pointer-test and gui passed. After curve smoothing, reran test and display_latency successfully. Login ready in 6.88 seconds. See docs/evidence/m7/login.png. Next Integrate the application shell.

### Add role-aware navigation and a scoped incident drawer

After b372632, TCG shell_test passed modal capture, compact navigation, reduced motion and live camera incident linking. A dashboard process received SIGTERM after revocation. Removed the abandoned temporary profile and reran dashboards successfully including all five roles and re-enrollment. Moving the transition from the page title to the selection stripe reduced median settled-title time from 133.8 to 59.6 ms, zero dropped input. Next Modernize the operational views.

### Show scoped availability and stock charts on the five native dashboards

After 1d9ddfa TCG m5-gui passed. The new font had maximum coverage 254 for Abnormal load. Solid markers alongside labels restored exact state-colour checks, unchanged. TCG m6-gui passed all six scenes. Preserved initial five native captures in docs/evidence/m7. Next Implement and verify native 3D math, clipping and depth handling.

### Clip and depth-test native triangles and object identifiers

After 029d16a the first near-plane test placed the remaining polygon outside the viewport. Moved its apex to distance 40 and required the centre to be picked. ASan and UBSan passed 721 camera positions. TCG make test passed including probe serial 3D visibility verified. Next Integrate orbit, pan, zoom and the authorized floor geometry.

### First twin after c26e1fb

Integrated the Ring 3 rasterizer with the scoped MallShell cache. TCG
camera, depth picking and live telemetry tests passed after eliminating
unnecessary re-rasterization and floating-point edge steps. See
[the test log](TEST_REPORT.md#first-interactive-twin-after-c26e1fb)
and [renderer notes](RENDERER.md). Next measure active frame rates,
add quality settings and complete the acceptance work.

### Measure full-turn frame rates and persist bounded workstation display preferences

After 34f01b7 TCG and KVM passed orbit, persistence, regression, twin and shell tests. WSLg mapped the KVM GTK login and clean builds agreed. See TEST_REPORT.md for measured single and dual results. Next Verify larger framebuffer layouts and finish graphical review.

### Fit operational views to larger guest framebuffers and verify 1080p picks

After 71fc661, verified the larger workspace under TCG and KVM, plus KVM pointer regression. The initial KVM timeout and two successful repeats are recorded in TEST_REPORT.md. Next Extend object and role checks and close the audited camera export requirement.

### Audit and export confirmed synthetic camera stills on Core

After 16acc1e the FR-07 export and subscription checks passed on KVM and TCG with reboot verification. M6 role grants are unchanged. Additional twin test coordinates remain under review. Next Verify expanded picking on both accelerators then display scheduler queues and track allocations.

### Expose live scheduler queues and resource usage and exercise scoped 3D picking

TCG and KVM passed both boot suites, expanded twin picks and mixed_test including replay. Six-guest RSS was 2275 to 2278 MiB and 2102 to 2102 MiB respectively. Recorded OS_CONCEPTS.md and reviewed the console. Continuous reliability and formal scheduler gates remain open. Next Finish motion and usability checks then run native scheduler comparisons.

### Animate control feedback and preserve visible alerts with quiet notifications

After d11ce80 both accelerators passed shell_test with keyboard quiet mode, flags 35 and a visible alarm. Both passed energy and controls scenes including two scheduled events, operation confirmation and observer checks. Scope audit recorded in PROJECT_SPEC.md. Next Compare isolated FCFS and round robin boots with production MLFQ.

### Compare three boot-selected kernel schedules under measured workloads

After 12cb963 all 324 jobs passed on KVM and TCG. Captured raw trials, charts and methods. Standard boot, probe, invalid role and keyboard checks passed on both. Next Stress renderer allocation, repeated sessions and fault recovery before final regressions.

### Exercise guest graphics quota recovery and repeated authenticated scene lifecycles

Both accelerators passed quota, boot, negative, recovery and resource stress after 97b5b55. The sanitizer checks passed. The isolated reliability driver is in rehearsal and remains unverified. Next Validate reliability instrumentation, review failure and security coverage and run full regression.

## M7 recovery from 9552d6d

Recovered the untracked acceptance and reliability runners. The original
short run rejected WS-06's expected stale interval. The corrected oracle
requires exactly one stale, offline and online sequence for that identity
inside the restart window. Unrelated outages, auth and storage failures
remain fatal. The independent mutation test rejected 31 bad traces.
A KVM rehearsal took 159.66 monotonic seconds, recorded eight commands
and replayed a 340-record prefix. This is preparatory evidence only.

## M7 layer selection

Added a permission-filtered dropdown and keyboard navigation while
preserving the layer shortcut. Resolved the signed coordinate warning
by keeping the popup bound unsigned. Clang raster sanitizers passed.
The KVM and TCG twin, 1080p and shell tests passed. A host termination
(signal 15) during the first sandbox TCG HD boot interrupted the runner
at MallFS mount. Preserved the serial output and repeated HD and shell
in host TCG. No guest panic was recorded. The negative menu test clicks
the administrator incident coordinate after tenant reauthentication.

## Guest demonstration footage

Recorded the post-login KVM workstation at b4be6f2. The 50.28 s
capture has 503 complete 1280 × 720 frames and 199 distinct RGB
inputs. FFmpeg 7.0.2 decoded all frames. The recording starts after
authentication, uses a throwaway identity and contains the actual
camera outage and recovery. No device command was issued. The movie
and chapter timings stay under ignored build/recording.

## M7 security and fault review

Reviewed Core dispatch, metadata, workstation decoding, menu capture,
renderer bounds, partial allocation, service authority and offline
trust boundaries. Both accelerators passed regression, stress,
restored hash checks, ordinary and issued account tests, pointer,
GTK launch, field isolation, gateway and scoped operation tests.
The full suite is still in progress. See TEST_REPORT.md.

## Final operations and scheduling regression

KVM and TCG passed both M5 and M6 integration targets, including
issued-profile and concurrent ten-guest shutdown checks. Both WSLg
mapped-window tests passed. Each native scheduler rerun completed
162 jobs. Both JSON files exactly matched the archived trials.

## Final regression drivers passed

The 22-stage runs on KVM and TCG exited zero on the unchanged b4be6f2
guest. Render and title timings, six-session resource samples and
two clean builds per accelerator are recorded in TEST_REPORT.md.
The acceptance runners now guard against disabled assertions and
stress artifacts. Full reliability began only after these runs.

## Both final continuous hours passed

Both six-guest deployments ran after the complete 22-stage regressions
at beb6c5b. KVM lasted 3614.560 seconds and TCG 3616.422 seconds by
the monotonic host clock. Each had 61 fault and orbit cycles, 26
confirmed outcomes and one planned WS-06 replacement. Independent
replays preserved 888 and 879 records respectively. The summarizer
rejected a short rehearsal. Two additional clean builds matched.

## Local package construction

Extracted a tracked-path source archive in a temporary directory.
It rebuilt all images and matched both deployed role binaries, the
ELF and the initrd. Checked that private directory paths, node keys,
account files, build paths and unapproved suffixes are refused.
Use scripts/release.py for a local package with a commit identifier
and hashes. No provisioning data or test disks enter the archive.

## Release and runtime gallery

The initial local release at 0921fc9 rebuilt and validated the manifest.
Collected 39 final KVM framebuffer dumps from the normal boot, WSLg,
GTK, lifecycle and endurance checks. The before views remain from the
M6 baseline. M7_REPORT.md indexes each requested evidence category.

## Academic report and presentation

Built the Markdown report into an editable DOCX with eight figures,
six tables and seventeen major headings after the title page. The
initial style lookup missed Pandoc's heading aliases. Resolved styles
by their actual names, fixed table widths and checked section breaks
after reopening the file. The presentation has 20 editable slides,
including architecture shapes and charts from measured data. Parsed
all XML, checked shape bounds and estimated line fit with Ubuntu fonts.
Every embedded image matches an original guest PNG by SHA-256. Office
rendering can vary with fonts. Final submission date is unspecified.

## Demo and viva

Checked 21 distinct documented demonstration commands using make
dry runs and validated the scenario targets against the simulator
parser. The acceptance runs provide the live equivalents on disposable
profiles. The guide covers a short route and the extended operations,
recording, restart and audit sequence. The viva discusses mechanisms,
measured comparisons and limitations. The original handouts remain
private.

## M7 handover boundary

Final evidence is indexed in M7_REPORT.md. The source, two boot images,
academic outputs, recording and guides are staged by scripts/release.py.
The artifact REVISION identifies the complete checkpoint without a
self-referential source hash. Regenerate the two packages and verify
the manifests after the last documentation commit. No guest sources
changed after b4be6f2. All private data stays outside Git.

## M7.1 entry

Verified a clean 58dba33 on feature/final-release. The operator's
build/auto logs end at 19:03 PKT on 28 December. Core reported five
sessions then zero, with field transitions and missed replies preceding
station drops. Preserved logs in build/m71/manual outside Git before
any new launch. Original M7 results are historical only.

### M7.1 baseline investigation

On WSLg and KVM, scripts/interactive.py drives make mall-five via per-VM
QMP and verifies the window PIDs. The first two attempts on stopped-profile
copies coincided with strong host I/O pressure. Core logged a type 4 FLUSH
timeout on the first. The second hit the 90 s LAN deadline while Core
was writing individual device transitions. WSL I/O full avg10 reached
30.76%, with 4.9 GiB available and no corresponding memory stall increase.
On a subsequent successful unmodified M7 run (build/m71/m7w), readiness
took 14.985 s. The last of five concurrent logins synced at 2.928 s.
Two moving views produced 214 and 210 draws in 4003 ticks each. A separate
8.8 s QMP pause of Core produced five stale transitions and five offline
resets. The 3500-tick client cutoff precedes input processing and is shorter
than the 6000-tick server presence lease. The operator's original outage
does not have a simultaneous host trace. Do not infer its host trigger.

### M7.1 profile comparison

The first adaptive build exposed missing float helpers in the integer-only
center object. Moved camera scaling to raster.c, which already uses SSE2.
Both the sanitized host raster suite and the new half-scale pick assertions
passed. WSLg with six KVM guests reported display codes 0, 1 and 2 and
finished both concurrent orbits per profile. The per-guest measured rates
were 30.67, 30.59 and 31.11 guest FPS. Balanced keeps full detail until
measured rendering requires adaptation. Keep it as the default. See the
M7.1 measurements for the conditions of this comparison.

### M7.1 graphical acceptance driver

KVM and WSLg on disposable issued media passed sequential sign-in,
the first 65-second role rehearsal, scoped camera loss, authorized
door and lighting outcomes, private stock movement, reports and WS-06
restart after deliberate closure. A separate four-guest run passed.
The six-guest disk-backed delay run had zero offline transitions.
See M71_PERFORMANCE.md. Keep the uninterrupted 30-minute and dual-hour
gates separate from these short runs.

### Native host bridge and editor setup

Compiled the 64-bit .NET Framework Windows Forms controller from WSL.
The Windows shell showed a security warning for the UNC path. Canceled
that attempt and used the intended local Windows pair of EXE and INI.
The test harness now copies only the controller and driver to a private
temporary directory on Windows. Mapped status, missing-installation and
missing-simulator diagnostics passed. Active groups and cold startup are
separate acceptance items. scripts/launcher_test.py validated the new
VS Code task targets, profile rejection and fallback argument selection.

### 29 December 2026 • second storage correction

The first real half-hour attempt exposed slow synchronous writes during
a command. Two stations protected their cached screens and recovered.
The automated route failed when a navigation click was blocked. See
TEST_REPORT.md. Changed Core to transmit queued replies before the
next storage sweep and atomically record a positive controller result
with its matching observation. Kept the pending write separate, preserved
both event IDs, and verified reboot replay on temporary volumes. The
guarded delay test passed on WSLg. Keep the 1,253 s failed run apart
from the fresh sustained exercise.

The next real run (sustained71) encountered a single stock journal
write of 19,821,102 thousand cycles in one PIT tick. All five users
recovered, but a safe Reports click during the delay disappeared.
The new guard-nav-before test reproduced the missed click during a
controlled pause. center_draw cleared the captured press every frame.
Cancel in-flight gestures at a stale-state boundary and retain the
ability to navigate locally. Keep confirmation disabled throughout.

The interactive-final KVM attempt at 4843e3f completed 32 cycles,
64 confirmed commands and 32 private stock additions. The last
[complete sample](evidence/m71/kvm-before-expiry.jsonl) was at 1750.009 s
from launch. All five sessions then reached their 1,800 guest second
absolute limit before the final host monotonic check. No offline,
stale or forced reauthentication event occurred. Correct expiry is
not counted as a successful half-hour trace. Retain the failed exit.
TCG with the same policy exposed a networked Limine allocation failure.
Measured 128, 160 and 192 MiB and changed only TCG workstation RAM.

### 29 December • final regression

The boot-memory correction is 97c6b49, the 30-minute trace eeb35b8
and Windows verification 6e18a44. The heartbeat test correction at
206ddd9 passed both full 22-stage runs. Kernel, initrd, server and
workstation digests matched across the two trees. The same Windows
executable passed a second complete four- and six-guest run on these
images, including shutdown, audit prefix, duplicate rejection and restart.
The two independent uninterrupted exercises started after these gates.

### 29 December • endurance and academic files

Checkpoint b226978 records both uninterrupted hours including audit
replay. Two KVM WSLg trials hit absolute expiry before the host timer.
A separately issued lab group passed 1,800.049 host seconds with
32 cycles. The TCG issued-profile result remains 1,800.064 seconds.
The numeric reader rejects interchanged policy labels. Regenerated the
report with 141 paragraphs, eight figures and six tables, and the
24-slide editable presentation. Both archives, document structure
and slide bounds passed. A secondary Ubuntu-font line-fit estimate
reported no overflowing text boxes. No release action is authorized.

### 29 December • local release checks

The candidate c66c328 independently rebuilt from the ZIP and booted
both groups from prebuilt images with new local test identities. The
original M7 ZIP still hashed to
`e87214319fbd32d1267dbda6438f4d334a212ab08576776bc2cc1053d497e198`.
No credentials, private keys, handouts or writable media entered the
release. The handover checkpoint changes only recovery documentation.
Use its REVISION, adjacent sidecar, internal SHA256SUMS and local
build/m71/final.log to identify and recheck the delivered files.

## M7.2 development in the sanitized copy

The original checkout remains at 7973773. Its sanitized counterpart
is c5022fe. Both archived guest images matched the independent M7.1
baseline rebuild. The new workstation uses the seventh checked display
bit for Midnight. Zero and the pre-existing six-bit values use Graphite.
Core and the kernel start in Graphite independently. Theme changes
invalidate solid materials and cached viewport pixels. No camera,
geometry, authorization, lease, or frame scheduling code was changed.

A 7,362,560-byte boot archive triggered a captured Limine high memory
allocator panic at 128 MiB before the kernel entry point. Keep complete
DWARF on the host and strip debugging sections from the archive copies.
The resulting 2,191,360-byte USTAR boots without increasing guest RAM.
A concurrent roles run found a 74-tick admission sample. A pending
PIT interrupt could preempt the one-store probe immediately after
its first IRET. Its initial frame masks interrupts through that store
and exit. The pressure worker still runs preemptibly. The 64–66 tick
assertion is unchanged. Retesting passed the five-role matrix with
120 checks. Real GTK tests also passed theme switching and two reboots,
3D picking, authenticated camera preview and signal loss, energy,
lighting, projection, drag, zoom and tenant scope. An earlier capture
during high host I/O correctly blocked stale preview pixels. The UI
now labels the device state as last known during that condition.

### Windows controller

Windows .NET Framework x64 compiled the Graphite controller with
warnings as errors. Windows ShellExecute opened the executable from a
temporary local folder. Missing installation and missing scenario script
checks produced setup errors. The real Windows smoke driver exercised
Standard Quality and Complete Performance, both Diagnostics dialogs,
duplicate prevention, reopen, restart and clean stops. Only station 2
changed PID on restart. Both private test copies kept their audit
prefixes. The adjacent ini now uses the selected distro's home directory.
Build metadata and personal Linux paths stay out of the screenshots.

### Private history and release media

The filtered development history retains all 143 earlier commits, six
annotated tags and all branch tips. Compared every parent, timestamp,
message and attribution after the contact-address substitution. Scanned
the history with Gitleaks 8.24.3 and checked 1,609 unique blobs,
including nested vendor content. The initial visual inventory held 180
unique PNGs. The approved report and slides are generated from reviewed
inputs. scripts/media_test.py exercised property and thumbnail removal,
fixed ZIP timestamps and rejection of external links. On the guest at
a75998f, the KVM post-login recording yielded 505 frames at 10 Hz, with
185 distinct input frames. Reviewed the decoded sequence, compared every
frame hash before and after metadata removal and reproduced the reviewed
file byte for byte. Original hand-ins and credentials remain local.
The final refs and finished package require their own pre-upload check.

### M7.2 regression and pointer delivery

The first concurrent KVM role attempt reported a stale operation during
host pressure. An isolated role repeat and the complete KVM regression
passed at the original limits. Another host runner ended on SIGTERM and
was rerun from the beginning. Only the completed run counts.

In the TCG six-guest profile test, the Security guest remained online
at page 0 with zero dropped events. Its pointer count went from 9 to 11
while the previous foreground guest went from 9 to 10. A normal click
sequence delivered all three events to Security. Changed the X11 driver
to activate the intended window, check focus and verify two actual
cursor pixels before each click. The bound remains 180 seconds and the
test still sends each click once. Fresh four- and six-guest checks on
both accelerators passed. The ten-VM isolation tests passed as well.

The KVM run passed all 23 stages on the same image pair, including
resolution and theme changes, independent rebuilds and 18 3D cycles.
Two Balanced orbits ran at 31.92 and 31.71 FPS. The 12 title updates
had a 36.0 ms median. The graphical review includes five dashboards,
energy, inventory, reports, confirmations, settings and a 1080p pick.

### Both accelerator suites

TCG repeated all of M6 integration and passed every subsequent stage.
Both stage ledgers contain 23 completions. The KVM and TCG scheduler
runs each completed nine independent boots with matching trial files.
The M7.2 orbit and title measurements and all four normal build
digests are in TEST_REPORT.md and M72_REPORT.md. Rechecked the
original M7 and M7.1 ZIP sidecars. Neither original archive changed.

## M7.2 continuous reliability

The [two six-guest runs](RELIABILITY.md) reached 3614.848 monotonic
seconds under KVM and 3614.979 under TCG. Each completed 61 cycles of
camera loss, recovery and orbit with 26 matched commands and outcomes.
The planned [WS-06 replacement](evidence/m72/operations/soak-recovered.png)
required a fresh login. Both independent Core boots validated the audit
prefix. See the [Core counters](evidence/m72/soak-core.png). Endurance
accounts used longer session limits than the default operator policy.

### WSLg and measured workload controls

The M7.1 and M7.2 comparison used a matched disk pair, a reverse-order
disk pair and a memory-backed pair. See M72_REPORT.md for all runs.
In memory they averaged 30.571 and 30.501 FPS per moving view, 12.543 and 13.937
guest ms per paint, 1381 and 1380 MiB summed RSS and 11.67 and 12.23 percent
host CPU. The first disk-backed M7.2 run recorded high host I/O pressure,
a long journal operation and slow login. Reverse order did not reproduce
that delay. All six paused Core runs retained the five sessions and
blocked replay. A separate 65.002-second role exercise verified WS-06
replacement with a fresh login and the prior station identity.

### Instrumentation correction

A partial serial line interrupted one measurement. The in-flight
number was excluded. Checked every split of one-, three- and four-digit
records with LF and CRLF and rejected damaged fields. Repeated both
memory-backed workloads and the live five-role restart exercise using
the complete-line parser. No guest or permission code changed.

### Candidate assembly

The refreshed documents use M7.2 measurements, approved images
and labelled historical comparisons. Reopened the final report in
Word with 18 pages, eight figures and six tables. The revised 24-slide
deck passed native PowerPoint shape checks with no text overflow.
The optional PDF preview timed out. Word pagination was checked
directly. No PDF is distributed. The Office generator omits properties,
thumbnails, template creation IDs and printer settings. All 22 embedded
image instances matched reviewed PNGs. The post-login MP4 remains
separate from raw capture material.

Use the short ID from REVISION for the new M7.2-RC directory. The
assembled ZIP must pass exact payload, source and notice checks, clean
rebuilds and both fresh group boots. Require audit and private remote
verification before handover. No merge or official tag.

## 2026-12-30 · Graphite Stage 1 handover

Verified the private 26bc536 prerelease, extracted it independently
and tested both deployment sizes with fresh local issuance. Corrected
the Core test's sensitivity to guest boot order. The [Stage 1 report](FINAL_STAGE_1_REPORT.md)
separates the new checks from archived endurance evidence. The
[inventory](FINAL_DOCUMENTATION_INVENTORY.md) identifies commands,
source and evidence for later documentation.

The owner confirmed physical Explorer opening. Startup from a stopped
Ubuntu-24.04 distribution still requires the [Windows procedure](FINAL_RELEASE_CHECKLIST.md).
Keep the manual test installation separate and resume Stage 1 there.
No subsequent stage or publication was started.

## 2026-12-30 · Stage 1 complete

Resumed from `da6fc72`. The owner's Windows screenshot shows Ubuntu-24.04
Stopped and then Running. The new 17:50:25 Complete Balanced KVM launch
reached Core and five secure stations on the disposable installation.
Both sizes were stopped at follow-up. Preserved the seven logs privately
and verified the RC files and original review archive. [Check 05.81](FINAL_STAGE_1_REPORT.md#windows-acceptance)
joins 05.80 and the 297 archived passes for a total of 299. The local
documentation checkpoint closes Stage 1. Stage 2 remains unstarted.

## 2026-12-30 · Stage 2 user documentation

Started from `aa1f72a`. Added the [complete manual](USER_MANUAL.md)
and [quick start](QUICK_START.md). Delivered and verified the editable
Word document and both PDFs locally. The [Stage 2 report](FINAL_STAGE_2_REPORT.md)
records measured page counts, checksums, command coverage, disposable
deployments and the successful retests after storage and status timeouts.
No guest source, issued deployment or remote was changed. Await Stage 3
authorization.

## Graphite v1.0.0 · Stage 4

Prepared the [release](FINAL_RELEASE_REPORT.md) from 5d4234e with the
approved MIT license, portable configuration and revised operator guides.
Preserved the original guest binaries, historical tests and attribution.
The distribution manifest and CI record are tied to the tagged revision.
