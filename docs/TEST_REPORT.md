# MallOS verification record

## Stage 1 · 30 December 2026

**Complete · 299 passed, 0 failed, 0 open.** The unchanged independent
audit of `26bc536` accounts for 297 passes. The owner confirmed physical
Explorer launch (05.80) and performed the cold WSL check (05.81).
PowerShell showed Ubuntu-24.04 Stopped and then Running. The new
17:50:25 Complete Balanced KVM launch reached six guests. The desktop
showed Core and five sign-in screens. All five station logs recorded
`MallShell secure` and Core reported five secure stations online.
Both disposable sizes subsequently reported Stopped with no guest PIDs.
See the [Windows evidence](FINAL_STAGE_1_REPORT.md#windows-acceptance)
and [release checklist](FINAL_RELEASE_CHECKLIST.md).

The Core concurrency test had a race under uneven boot load. In the
failed run, the first of three healthy clients disconnected before the
third reached Core. The corrected host test holds the clients at network
initialization until all three are ready. Both KVM and TCG reached
three simultaneous authenticated peers even with delayed WS-04 startup.
The timeout, heartbeat, disconnect and identity checks are unchanged.
The release images and session policies are unchanged.

## M7.2 regression at a75998f

[Recorded completions, samples and latencies](evidence/m72/performance.json)
cover 23 stages for each accelerator. KVM and TCG ran in separate source
copies with matching inputs. The release guest was unchanged throughout.
Both suites ran the fault oracle, build, base regression, stress, normal
image restoration, hash check, fresh and issued-profile account tests,
pointer and GTK tests, M5 and M6 integration, raster sanitizers, scheduler
lab, shell, twin, orbit, 1080p, resource lifecycle, title latency, clean
rebuilds, final hash check and theme round trip.

- The first concurrent KVM role attempt reached the stale guard under
  host pressure. Repeated the 120 checks and full regression at the
  same deadlines. A separate runner interrupted by SIGTERM is excluded.
- In TCG integration one pointer move reached the prior GTK window.
  Both guests remained connected with zero dropped input. The driver now
  activates the intended window and verifies focus, tip and arrow pixels
  before clicking. All original assertions remain. Repeated profile-test
  on KVM and TCG, including the ten-VM isolation check. Repeated the
  complete TCG M6 integration stage and ran every subsequent stage.
  The time gap in the trace is between stages. No soak was resumed.
- Both guest builds passed five-role and cross-shop denials, pinning,
  revocation, expiry, stale recovery and event replay. The 2D plan and
  native 3D tests covered scoped picks, projection, pan, orbit, tilt,
  explosion and live faults. The two-reboot test compared the restored
  scene pixels against the original. Each resource test covered six
  authenticated sessions and 18 scene cycles without observed drift.
- The [gallery and performance table](M72_REPORT.md) separate the new
  captures from the M7.1 references. See [scheduler results](SCHEDULER.md)
  for the current 324 jobs. On both accelerators the normal build before
  stress and after restoration matched two clean builds.

| Normal build artifact | SHA-256 |
|---|---|
| mallos.elf | `8803b2b1516b38477068418226c1a75840ac4e9cf3d0ad5df5fefa1b9acc71dd` |
| initrd.tar | `a964fcc86f5b7850ff30b9ec251f53dc50ccc0080a103b14618b0a070365481f` |
| server.img | `d3b2792a007f685987b6b2b03d673122cccc6cdd6a5bc9b0bb9245adf2e1fb1e` |
| workstation.img | `cac61b0532b8f869f6374c699da7c1459747f6f465ffe792a8c0c6b532bfe0e2` |

For M7 see the [final regression](#m7-final-regression-on-b4be6f2),
[boot-selected scheduler trials](SCHEDULER.md),
[continuous exercises](RELIABILITY.md) and [handover](M7_REPORT.md).
Earlier entries retain their original milestone context.

# MallOS M4 verification

Verified 20 December 2026 on feature/network-authentication, based on the verified
M3 commit 6ae71f7. The M3 and M2 sections below are historical evidence.
For subsystem detail see [M4 verification](#m4-subsystem-verification).
The [network guide](NETWORK.md) covers running the demonstration.
See the [development account tests](#development-account-tests) for the most recent changes.
See the [post-verification results](#post-verification-launch-profiles)
for the launcher, pointer and current regression evidence.

## Acceptance record

Run `make -j8 images`, `make reproducible` and `make regression ACCEL=tcg`.
Use ACCEL=kvm for the same targets on a KVM host. Run `make stress`
separately and restore the normal workload with `make -j8 images`.
For the original M4 gate, KVM evidence was collected in groups,
including targeted reruns.
The TCG regression completed as a single invocation. The process
self-test timing fix was then checked on both accelerators. The original
guest checkpoint was 407de79. Timings below are local samples from that gate.

| Gate | Evidence |
|---|---|
| M1 | Both UEFI roles, serial and framebuffer probes, invalid role panic |
| M2 | Scheduler accounting, resource reclamation, protected address spaces, four expected user page faults and capability checks |
| M3 | IPC, synchronization, v1 power cut and replay, corrupt initrd, disk error, input, masking and focus. Both normal runs recorded 110 key events, 8 pointer events and 190 paints |
| Normal login ready | TCG 8.59 s, KVM 7.18 s in the final standalone checks |
| Network | Two-driver exchange and bounds, link recovery, ARP, ICMP, UDP, dropped TCP segment, FIN, partial I/O and independent three-client streams |
| Cryptography and protocol | In-guest known answers, pinned TLS success, unknown, untrusted, expired, name mismatch, pin mismatch and altered ciphertext cases. In-guest codec and host sanitizer checks |
| Authority | Valid and disabled users, lockout, five roles and 120 module checks, tenant isolation, enrollment changes, live revocation, idle and absolute limits, logout and reconnect |
| Media and audit | v2 migration and multi-block recovery, stale and corrupt records, reboot, authorized query, unauthorized read and modification denial, full-volume refusal |
| Distributed state | Heartbeats, independent peer, authorized subscription, duplicate handling, replay, snapshot and retained launch volumes |

Both TCG and KVM passed the listed gates and the five-workstation
GUI suite. Separate 12,000-tick scheduler runs on the final kernel
passed both roles, input, the invalid-role case and the storage probe.
Stress login readiness was 29.66 s on TCG and 29.08 s on KVM. The
project-wide one-hour soak remains reserved for final project testing.
A host process check after shutdown found no running QEMU guests.

The original credential-free boot paths remain available. The launcher
test used two runs of one server with three stations and proved ordered
shutdown by checking child PIDs and the data prefix. A separate offline
provisioning run produced six distinct node files for a five-station LAN,
checked private file modes, and rejected a repeat invocation without
changing any output. Inspect build/tcg/regression.txt, build/kvm/platform-suite.txt,
build/kvm/network-suite.txt and build/kvm/session-retest.txt for local
run history. The KVM network log includes the diagnosed boot assertion
described at the end of this report. Final standalone serial tests and
stress logs are under the respective build directories.

## Graphical login demonstration

These are original 1280 × 720 QEMU framebuffer captures from the TCG
run of scripts/gui.py. It drove PS/2 input on the workstation image.
The server VM authenticated each account, assigned its role and
published committed events. The temporary handout remained on the host.

| Interaction | Capture |
|---|---|
| Connect using the issued identity | [Verified connection and login](evidence/m4/login.png) |
| Enter invalid credentials | [Masked input](evidence/m4/masked.png) and [rejection](evidence/m4/denied.png) |
| Sign in with a registered user | [System Administrator](evidence/m4/activity.png) |
| Compare authorized module lists | [Mall Manager](evidence/m4/manager.png), [Security Operator](evidence/m4/security.png), [Facilities Operator](evidence/m4/facilities.png), [Tenant](evidence/m4/tenant.png) |
| Inspect the server VM | [Five simultaneous sessions](evidence/m4/server.png) |
| Suppress packets, then remove carrier | [Stale event feed](evidence/m4/stale.png) and [offline login screen](evidence/m4/offline.png) |
| Restore carrier and reauthenticate | [Reconnected](evidence/m4/reconnected.png) and [missed events](evidence/m4/recovered.png) |
| End access | [Mouse logout](evidence/m4/logout.png), [idle expiration](evidence/m4/expired.png), [unenrolled peer](evidence/m4/unenrolled.png) |

The administrator saw sign-ins 20–24. With WS-02 isolated, the tenant
on WS-06 signed out. Login was required after reconnection. The feed
then displayed the missed logout (25), station disconnect and session
loss (26–27), new station connection (28) and sign-in (29), without
duplicate IDs. The TCG harness measured 0.54 seconds from pressing
Enter for the tenant to capturing the administrator's updated activity
table. The measurement includes login, polling and screen capture.
The corresponding KVM sample took 0.35 seconds. These are individual
local samples that include the capture delay.

## Reproducibility

`make reproducible` compared this build and two new clean directories
with the same toolchain. Both ESPs were read back through mcopy and
checked byte for byte against the standalone kernel and initrd.
The corrected kernel is 658,864 bytes and the initrd is 6,645,760 bytes.

| File | SHA-256 |
|---|---|
| mallos.elf | `2df7f4ccc9676bd960fcdc2f7598cb23f2499e058aa300e8d44e7c8bff6e04a3` |
| initrd.tar | `3f2c06f6bd95b3adcc6d6b91a5ff6611d128b3eb4d8aa77a1b375eb48c6d2282` |
| server.img | `c5507f8a04033429d61b9e89e25c9af8770ae19debf0c3d54ccab3861e9fbdd9` |
| workstation.img | `4ab316a8fbccc1e51a7dd43d3f73344f63b6b83c8ad156487d95e0d4934a7fb1` |

# MallOS M3 verification

Verified 19 December 2026 on feature/userland-gui at code checkpoint
10e489a. The starting tree was clean at 955d5b4. Before implementation
both TCG and host KVM passed the original three-image suite. See the
[project log](PROJECT_LOG.md) for baseline measurements. All normal
M3 tests still require the M1 framebuffer glyphs, M2 fault vectors,
per-worker preemption, syscall and memory checks below. The expected
module count is now one. The workstation is sampled before the shell
replaces the original diagnostics screen.

## Reproduction

Use the [audited environment](../ENVIRONMENT.md). Run in Bash from the
repository root. Use KVM where the host exposes it.

```bash
set -e
make -s clean
make -s -j6 all build/invalid.img build/probe.img
hashes=$(sha256sum build/mallos.elf build/initrd.tar build/user/*.elf build/*.img)
make -s clean
make -s -j6 all build/invalid.img build/probe.img
printf '%s\n' "$hashes" | sha256sum -c -
for file in build/*.img
do
    for object in mallos.elf initrd.tar
    do
        mcopy -i "$file@@1048576" "::/boot/$object" - | cmp - "build/$object"
    done
done
for accel in tcg kvm
do
    make -s -j2 recovery negative ACCEL="$accel"
    make -s -j6 test ACCEL="$accel"
done
```

All twelve SHA-256 checks and all eight extracted-file comparisons
passed. The builds used warnings as errors. Checksums depend on the
toolchain and source path. The two normal builds produced these values.

| Artifact | SHA-256 |
|---|---|
| Kernel | 026df4c7884974129ea43a39f388ceb21282c2a984f721953c9770ef35877d00 |
| USTAR | 603d34c4139c4aa3193a55803769fdcbd0bf992161f7dc9ff03f684f07c17426 |
| Server | edfc53b00530fbb5d7bc3886c4e4a376eed2730becbe2c42caf05aec7cfffefb |
| Workstation | b88308cab69010b231374a37cfee1e3d08d954134015949a2ae2500ef9e485b5 |

## Measured normal boots

Times are single observations in seconds, including firmware and menu.
Normal and probe times end at core completion. Login time includes the
first completed shell drawing. Invalid boots must halt on the role panic.

| Accelerator | Server | Workstation | Login | Invalid | Probe |
|---|---:|---:|---:|---:|---:|
| TCG | 6.43 | 6.48 | 7.03 | 3.32 | 7.33 |
| KVM host | 5.57 | 5.52 | 5.98 | 2.56 | 6.83 |

Both accelerators passed the following tests.

- Device registration, absent and invalid requests, PS/2 translated
  modifier, release and arrow events, 4,096 synthetic scan codes,
  malformed packet rejection, overflow, edge clamping and three mouse
  buttons during typing. The monitor probe moves from (640,360) to
  (675,340). Unprivileged workers get DENIED.
- A temporary 8,192-sector disk supplied known bytes in its final sector.
  The guest wrote and flushed the adjacent sector. The host compared both
  sectors and file length. The probe's one driver error is the deliberate
  511-byte request. Invalid LBA requests fail before dispatch.
- The USTAR module provided all six independent user ELFs, configuration
  and the atlas. A changed payload stopped boot before init. Descriptor
  tests included invalid paths, eight-slot exhaustion, private handles,
  read-only destinations, owner checks and exit cleanup.
- Ring 3 created, read, updated and removed files. The 4 KiB data bound,
  eighth inode, nonempty directory and open-file unlink guards held.
  A fresh QEMU boot read value one. The host then killed QEMU at the
  durable commit marker and checked that the log contained two while
  home storage still contained one. Both recovery boots replayed
  generation 19 and read two, including a separate nested file check.
  Bad metadata prevented mounting. A blkdebug read error on sector 1
  produced one driver error, zero writes and a completed server boot.
  Both fault cases preserved the data image byte for byte.
- Init and its IPC peer verified ordered delivery of 1,024 messages,
  split stream reads, short-buffer rejection, EOF on writer exit,
  notification, a shared frame and denied mapping attempts. Final
  channel, message and mapping counts were zero. The deliberate stale
  update produced 1,023 versus 1,024 protected increments. Spin, mutex,
  condition, semaphore and reader-writer tests passed with three expected
  invalid lock operations.
- The drawing probe made 64 updates and checked clipped pixels through
  QEMU. MallUI rejected overflow, skipped disabled controls and dispatched
  activation. scripts/interaction.py compared actual framebuffer bytes
  after editing and after changing a masked character. A click and six
  keyboard submissions produced seven unavailable responses. One empty
  submission showed a warning. No credentials were accepted. Workstation
  samples on each accelerator recorded 110 key events, eight pointer
  events, zero dropped inputs and 190 paints. Heap usage remained 32,768
  bytes with the shell loaded. Free frames stayed at 61,632 on TCG and
  61,636 on KVM throughout the interactive samples.

Inspect build/login.png, build/empty.png, build/masked.png,
build/pressed.png, build/unavailable.png and build/workstation.log.
The default harness overwrites generated artifacts on subsequent runs.

## Extended scheduler regression

An initial parallel KVM probe failed the inherited strict service bounds.
See the correction in [the log](PROJECT_LOG.md). The reruns used the
same limits and 90-second deadlines. make stress runs the same tests
sequentially. To reproduce the simultaneous boot workload use Bash.

```bash
make -s -j6 all build/probe.img build/invalid.img STRESS_TICKS=12000
for accel in tcg kvm
do
    printf '%s\n' build/{server,workstation,invalid,probe}.img |
        BOOT_TIMEOUT=90 ACCEL="$accel" xargs -P4 -n1 python3 scripts/qemu.py --test
done
make -s -j6 all build/probe.img build/invalid.img
```

| Accelerator | Server worker ticks | Workstation worker ticks | Probe worker ticks |
|---|---|---|---|
| TCG | 4313 / 3940 / 3747 | 4002 / 4001 / 3997 | 4313 / 3940 / 3747 |
| KVM | 3845 / 4312 / 3843 | 3844 / 4312 / 3844 | 4004 / 4002 / 3994 |

Invalid-role boots and graphical interaction checks passed in these
runs. The project-wide one-hour reliability soak remains outstanding.
The following historical M2 evidence applies to the earlier checkout.

# MallOS M2 verification

Verified on 19 December 2026 on `feature/kernel-core`. Code checkpoint
`9fed85c` descends from protocol commit `a1be3af`. The M1 baseline remains
tagged `v0.1.0-m1`. Tests ran locally in QEMU Q35 with 256 MiB and OVMF.

## Clean builds and normal integration

From the repository root, in Bash with the tools in [ENVIRONMENT.md](../ENVIRONMENT.md),
run the following commands.

```bash
set -e
make -s clean
make -s -j4 all build/invalid.img
hashes=$(sha256sum build/mallos.elf build/user/*.elf build/*.img)
make -s clean
make -s -j4 test ACCEL=tcg
printf '%s\n' "$hashes" | sha256sum -c -
for image in build/*.img
do
    mcopy -i "$image@@1048576" ::/boot/mallos.elf - | cmp - build/mallos.elf
done
make -s -j4 test ACCEL=kvm
```

All seven hashes matched. Each image contained the exact kernel. The
kernel SHA-256 in this checkout was
`d1c78e7cae41f8958721ba770dee381ff5e8e0ff4ef2af96de0959961d56b933`.
Limine checksums passed. Clang built with warnings as errors. There were
no observed assembler or linker warnings.

| Test | Result | Seconds to marker | Ticks | Switches | Preemptions | Syscalls |
|---|---|---:|---:|---:|---:|---:|
| TCG server | Pass | 6.38 | 1458 | 30557 | 374 | 877 |
| TCG workstation | Pass | 6.18 | 1458 | 30557 | 374 | 890 |
| TCG invalid | Expected panic | 3.11 | — | — | — | — |
| KVM server | Pass | 5.48 | 1474 | 30522 | 336 | 1445 |
| KVM workstation | Pass | 5.48 | 1470 | 30571 | 387 | 1357 |
| KVM invalid | Expected panic | 2.66 | — | — | — | — |

Times include firmware, the Limine menu and marker polling. Counters
come from the final STATS snapshot. They vary across boots. The harness
checks three snapshots per normal boot against interrupt counts, page
balance and uptime. Both roles ended with empty ready queues, 516 allocated
frames and 16,384 bytes of live heap for idle. KVM recorded 26 and 23
preemptions for the server workers and 23 and 24 for the workstation workers.

## Extended runs

`make -s -j4 stress ACCEL=tcg` and `make -s -j4 stress ACCEL=kvm` ran
12,000 ticks of competition per normal role. The deadline was 90 seconds
per image. Both included the invalid-role test. All four extended normal boots
used the final code checkpoint and verified per-worker exit records.

| Accelerator and role | Seconds | CPU service in ticks for three workers |
|---|---:|---|
| TCG server | 27.77 | 4004, 3997, 3999 |
| TCG workstation | 27.93 | 4315, 3377, 4308 |
| KVM server | 27.17 | 4004, 4002, 3994 |
| KVM workstation | 27.07 | 3189, 4409, 4402 |

Each worker must receive more than one quarter and less than five
twelfths of the workload. Service varied between boots, with the
smallest share in this table at 26.6%. Equal service is not guaranteed. The separate starvation test queues a background
thread behind a continuously runnable higher-priority thread. The first
background dispatch must fall within two ticks of the next 64-tick boost.
The interactive wakeup test allows ten ticks from a two-tick sleep request.

## Runtime acceptance checks

| Area | Evidence required on both roles |
|---|---|
| M1 | Ordered loader, role, memory, HHDM and completion lines. Screen samples for role and first-boot status. Invalid role panics with red banner |
| CPU | INT3 on IST returns a sentinel. At least 16 PIT deliveries with EOI. Ring 3 UD2 and CLI yield vectors 6 and 13 on the owning TSS stack |
| Physical memory | Three full allocation and reuse cycles. Eligibility, alignment, uniqueness, exhaustion, invalid and duplicate frees |
| Paging | Translate offsets, remap, CR3 isolation, page-table rollback on frame exhaustion, supervisor write faults with codes 2 and 3, cross-page user copies |
| Heap | 8,192 mixed-size allocations, payload checks, shuffled and invalid frees, full-arena reallocation and exhaustion |
| Threads and MLFQ | 20,000 voluntary switches with R11, XMM1 and stack checks, TCB exhaustion, blocked exclusion, preemption without yielding, wakeup, boosting, idle, cleanup |
| Processes | Distinct IDs, states, 16-slot exhaustion, parent-only wait, kill, status and resource recovery |
| ELF and syscalls | Truncated and malformed input rejection, CPL 3 check, real interrupt calls, denied capabilities, invalid numbers, pointer and size checks, thread creation, yield, sleep and 256-page heap limit |
| Containment | User page faults at another process's heap VA, the kernel, RX text and NX heap with codes 0x6, 0x5, 0x7 and 0x15. Two workers retain private data, exit with 41 and 42, and init collects them and exits zero |
| Diagnostics | M2 tick glyph, PID/TID and state records, measured scheduler, memory, syscall and per-vector counts. The harness requires timer preemption for each worker |

The scheduler's first integration run timed out after heap verification.
The boot thread outranked the voluntary-switch test workers while IRQs
were masked. Starting it at normal priority restored progress. The tests
also caught build-time assembly naming and inclusion problems. ELF
inspection exposed a BSS segment sharing an RX page. The linker now
aligns BSS independently.

Logs and PNG captures are generated under `build/` and replaced on the
next test. The harness disables reboot, records QEMU CPU reset traces,
collects registers and interrupt state on timeout and terminates VMs.
No unexplained resets, triple faults, hangs or panics occurred in the
reported passing runs. See [known limitations](KNOWN_ISSUES.md).

# M4 subsystem verification

The baseline in PROJECT_LOG.md and the M4 storage changes passed
`make -s -j2 recovery negative ACCEL=tcg` followed by
`make -s test ACCEL=tcg`. The separate `make storage ACCEL=tcg`
imported a real probe disk without changing its bytes and read the nested
record in Ring 3 on a full-size v2 volume. The guest wrote and compared
12,345 pattern bytes using unaligned writes. On a 16-inode, 16-block
fixture the guest exhausted both resources, checked FULL and reclaimed
all temporary allocations. A fresh VM read the old file before the
harness killed QEMU after commit. The host found TX only in redo at the
4095/4096 boundary. Damage to the logged data, commit checksum and
unlogged home metadata independently prevented mounting without writes.
Replay restored generation 48, 12 free blocks and both bytes. See
build/storage.log. These tests operate entirely on temporary images.
Host KVM also passed storage, recovery, negative and test with login at 6.03 s.

## Ethernet

`make ethernet` passed on TCG and KVM. Both 256-entry queue pairs
rejected TX number 257 before polling. Each node verified 256 peer
frames at the exchange marker on both runs. Node 1 reported link down
and up under QEMU monitor control and rejected an injected 1600-byte
frame while receiving fresh valid traffic. The harness exits by
terminating and waiting for both guests. No host network route is used.

## lwIP

`make transport` passed with ACCEL=tcg and ACCEL=kvm. Two guests
exchanged ARP request and reply, ICMP echo and UDP probe bytes. The LAN
relay discarded the first client TCP data segment, then observed a
retransmission with the same TCP sequence. Both guests checked exact
payload bytes and received FIN. This is a kernel transport test only.

## Socket checks

`make sockets` passed with TCG and KVM. Separate Ring 3 processes
exchanged 24,579 pattern bytes each way using sends up to 4 KiB and
receives up to 317 bytes. Tests covered an empty nonblocking accept,
an eight-tick timeout, invalid sources and read-only destinations,
endpoint ownership across processes, capability denial, server-only
routing, EOF, double close and filling the pool through TOO_MANY.
The supervisor checked zero occupied slots after both test programs
exited. KVM also passed the earlier transport and Ethernet checks.

## Four-node LAN

TCG and host KVM passed `make cluster`. The guest listener waited for
three concurrent accepts before handling the first stream. Each client
and the server validated data and EOF. The harness checked the
10.77.0.1–4 identities, guest roles, separate on-disk node numbers and
four child exit statuses. TCG also passed concurrent ethernet, transport
and sockets targets. The switch suppresses workstation-to-workstation
forwarding. No other segment is connected.

## Crypto platform

TCG and KVM passed `make crypto` in Ring 3. The guest checked the
BearSSL SHA-256 abc vector and Monocypher Argon2id 508-block fixture,
then required a valid boot epoch, rejected an incorrect seed size and
unwritable buffer, initialized HMAC_DRBG once, rejected a second seed
request, compared two outputs and verified memory clearing. No seed or
generated bytes are logged. The 508-block fixture is solely an upstream
test vector. The worker regression requires DENIED for both private calls.

## Mutual TLS

The TCG run of `make tls` verified an encrypted echo between Ring 3
processes with ephemeral development credentials. The relay observed
application records from both directions and searched frames for the
test payload. The server rejected a missing enrollment pin and a foreign
CA with validator 62 and an expired client with 54. The workstation
rejected an incorrect server DNS identity with 56 and a missing server
pin with 62. Flipping one encrypted payload byte, repairing only TCP
and delivering the frame produced BearSSL error 7 (bad MAC).
KVM passed all seven TLS cases with the same rejection codes. TCG passed recovery, storage, negative, test, cluster, sockets and crypto.

## MallProto codec

`make protocol ACCEL=tcg` passed. The sanitized host executable
processed 50,000 mutated inputs. Both guests tested every split point
for 13 types, invalid lengths and versions, unknown types, duplicates,
string termination and state gates. A real TLS client split HELLO after
three bytes, then sent its remainder and QUERY together. The server
returned correlated ACK and NO_AUTH. The client checked both.
KVM passed make protocol including clean termination of both peers.

## Native listener

TCG and KVM passed `make core`. The server logged the core.elf process
and three concurrent verified HELLO exchanges. Each guest first tested
a false node ID and a protected query without login. Node 2 disconnected
early and both remaining peers finished their heartbeat probes. All
three clients exited zero. TCG protocol, negative, storage, recovery and
M1–M3 test passed after boot integration.

## Persistent records

`make database ACCEL=tcg` verified 11 initial records including the
six hashed accounts. The test removed the bootstrap file before reboot,
compared the original record prefix and verified SHA-256 links. A failed
sector-zero home write left LOG2. Guest replay loaded 13 records and
appended number 14. Changing an account byte and repairing only MallFS
checksums allowed a v2 mount but prevented MallDB from opening the
listener. Init checked denied open, creation, unlink and bootstrap
access. TCG core, storage, protocol, recovery, negative and test passed.

## Central login

TCG and KVM passed `make auth` with three simultaneous guests. One
authenticated with a valid Argon2id account, tried a fabricated token,
read its true role despite claiming admin, logged out and tried to reuse
the token. Another failed three times and was refused even with a valid
password while locked. The third supplied a disabled account. The relay
searched captured bytes for the generated credentials and logs for the
passwords. No match. Both database accelerators passed with isolated
logs. TCG storage, negative, recovery, protocol, core and test passed.

## Roles

TCG `make roles` checked all five server-derived roles against independent
view and edit expectations for twelve modules in guest processes.
Non-admin changes, client role claims and another shop's inventory
scope were rejected. Authorized future actions returned UNSUPPORTED.

## Administrative transactions

TCG `make registry` booted three times with retained independent media.
The administrator first attempted an unconfirmed update, then changed
the manager role and revoked an active workstation. The server logged
the durable change before disconnect. The following boot rejected the
revoked TLS handshake and verified the new role on a different node.
The admin restored the previous role and enrollment, with duplicate
requests rejected. A third boot allowed the restored login. TCG auth,
roles and core passed.

## Session lifecycle

`make sessions ACCEL=tcg` used a three-second idle limit in test
configuration. A guest received SESSION_END and could no longer use its
token. A second guest reconnected five times, verifying the old token
both before and after fresh authentication, independent token generation
and logout. Six real TLS connections were observed for that station.
The auth regression passed alongside it.

## Heartbeat and link loss

TCG `make presence` forced node 2 link down through QEMU. Serial output
recorded online, stale, offline and online in that order. The reconnected
station had to authenticate again. Node 3 continued heartbeats without
a stale transition. TCG sessions and core regressions passed alongside.
See build/tcg/presence-server-1.log and presence-check-2.log.

## Event bus and synchronization

TCG and KVM passed make events. Two clients verified a shared login
event and private scope enforcement. A repeated read returned the same
sequence. A reconnect rejected the prior token and replayed committed
transitions after fresh login. A third station caused 260 denied queries,
then verified SNAPSHOT and CAUGHT_UP. TCG sessions and protocol passed.

## Audit enforcement

TCG make audit booted a server and three guest clients with a successful
admin read, manager refusal and disabled login. An independent reader
followed the file chain, verified each sequence and SHA-256 link, checked
actions, denial metadata and password absence, and verified an identical
prefix after reboot. A second run filled all 128 slots on an eight-block
volume. Further entries failed with UNAVAILABLE. A reboot refused to
listen and preserved all rows. The init suite tests VFS write and unlink
denial. See also make database for deliberate corruption.

## MallShell and five roles

KVM make gui passed on an actual server and five workstation images.
The test injects keys through QEMU, samples password masks, checks
incorrect-password feedback, compares five different sidebar regions,
and verifies committed remote events on the administrator screen.
With silent packet loss the last feed turns stale. Removing carrier
then returns the shell to login. Typing still updates pixels. Restoring
the link requires fresh login, then replays the remote logout once.
Keyboard and pointer logout, idle expiry and a separate unknown peer
test passed. QEMU monitor stdout is discarded to avoid recording input.

The first TCG run showed a carrier loss immediately triggers a write
error. It cannot reliably test the stale interval. The revised test
drops frames before removing carrier and verifies both transitions.
The legacy input test found a warning whose antialiased glyphs had
no fully opaque amber pixel. Added a solid indicator. TCG make test
then passed with 110 key events, eight pointer events and 190 paints.

## Core console

TCG make gui passed end to end with the aggregate status interface.
The server screen and serial output showed five secure connections,
five enrolled and online stations, five active sessions, five successful
sign-ins, one failure and 24 records (6,144 bytes). The traffic and
free-page counters were positive. The guest verifies access denial in
init and BAD_ADDRESS in the authorized process. The same run passed
the stale, offline, typed input, recovered logout, expiry and unknown
workstation checks. An earlier TCG process ended with signal 15 during
offline testing and was excluded. Its temporary volume was discarded.

## Additional session tests

TCG make registry passed all three phases with a fourth VM in phase
one. An administrator changed a live account assignment, the affected
client received SESSION_END with NO_AUTH, signed in with the new role
and proved the previous token unusable. The other active workstation
was revoked and disconnected. TCG make sessions verified the absolute
limit with eight periodic user queries, in addition to idle expiry and
five repeated secure reconnects.

## Process lifecycle timing

A KVM client reached the boot assertion for BLOCKED before session
startup. See the [project log](PROJECT_LOG.md) for the former timing
dependency and semaphore correction. The failing KVM group and the
equivalent TCG group passed on the rebuilt kernel. Both produced
PASS Process lifecycle ownership and limits in sessions-check-3.log
and the session suite passed idle expiry, absolute expiry and five
fresh reconnects. The initial failed run is excluded from these results.

## Post-verification launch profiles

On 20 December 2026 both TCG and KVM passed make launch-test and make
gui. The launcher test starts each size twice on disposable volumes.
It verifies per-node CA signatures, correspondence between public and
private keys, unique public keys, certificate fingerprints, pinned
identities, actual guest MAC and IPv4 logs, independent disk inodes,
durable server history, duplicate launch rejection and child cleanup.
The six-guest test calls the provision-five, headless-five and stop-five
targets. The separate GUI run signs in all five roles through MallShell,
checks five simultaneous server sessions and exercises reauthentication.
The four-guest default remains available.

### Six graphical guests

The graphical launcher test `python3 scripts/launchtest.py --gtk` passed
with both `ACCEL=tcg` and `ACCEL=kvm`. This exercised the actual
`make provision-five`, `make network-five` and `make stop-five` targets
with a temporary FIVE_DIR. Each workstation negotiated absolute input.
The harness activated the five GTK windows in turn, clicked both fields,
typed the issued test credentials and clicked Log in. All five clients
authenticated with roles 1–5 and synchronized. Both servers reported
`secure=5 enrolled=5 online=5 sessions=5 stale=0 success=5 failures=0`.
The six MAC suffixes 01–06 mapped to 10.77.0.1–6. Checks covered the
per-guest disks, certificates, pins, exclusive launch lock and cleanup.
The ordinary headless test still boots each size twice.

### Desktop input

`make pointer-test ACCEL=tcg` and `make pointer-test ACCEL=kvm` passed on
QEMU 8.2.2, Openbox and private Xvfb. The relative path reproduced the
reported mismatch. With the host at (880, 370), MallShell was still at
(640, 360). The first click captured input. Moving to (920, 380) advanced
the guest to (680, 370). This preserved the initial separation. The
signed delta and Y inversion were correct. Neither host acceleration
nor a framebuffer pitch error was needed to reproduce the problem.

After the change, both sample locations matched exactly. XFixes saw a
visible desktop cursor outside GTK, a transparent one over the absolute
guest and a transparent one after relative capture. The test checked
14 positions per display mode including a return to the first point.
At each position the full guest framebuffer had the tip and inner arrow
pixels at the predicted coordinates. Restoring the first position
reproduced the entire original frame. The guest stayed at 1280 × 720
throughout the windowed and 1600 × 900 fullscreen tests.

| Test | TCG | KVM |
|---|---|---|
| Centre, four corners, four edge midpoints, mirror thresholds and restoration | Pass in both modes | Pass in both modes |
| First-click focus, drag selection, typed replacement and masking | Pass in both modes | Pass in both modes |
| Press, drag off and release, last valid login pixel, successful authentication | Pass in both modes | Pass in both modes |
| Inactive module, both outside edges of Log out and first inside pixel | Pass in both modes | Pass in both modes |
| Last primary workstation input sample | 108 key, 90 pointer, 0 dropped | 108 key, 90 pointer, 0 dropped |
| Explicit PS/2 capture and relative movement | +40, +10 | +40, +10 |

TCG guest captures show [selection](evidence/m4/pointer/selection.png),
[bottom right](evidence/m4/pointer/corner.png) and
[pressed navigation](evidence/m4/pointer/logout.png). Guest captures
exclude the host cursor. Its visibility was measured separately.
These results do not cover physical displays, WSLg or Wayland.

The first extended Ring 3 drawing probe failed a new assertion. It
pressed ten pixels beyond the last masked glyph, then measured a
three-glyph drag from that padding. The caret correctly clamped to 64.
The corrected test asserts that clamp and computes its endpoint from
the visible text origin. It selects three characters in reverse, deletes
them and checks the length and cleared suffix. Both normal probe boots
and both recovery suites passed after correction.

### Extended boot verification

Separate clean trees ran `make -j6 stress` with 12,000 scheduler ticks
on TCG and KVM. Both passed the server, interactive workstation,
invalid-role panic and graphics/storage probe. The normal image
workload stayed at 1,200 ticks. Local measurements include boot and
initialization under concurrent host activity.

| Check | TCG | KVM |
|---|---|---|
| Normal standalone login ready | 6.98 s | 7.53 s |
| Extended standalone login ready | 30.55 s | 35.84 s |
| Standalone keyboard, mouse and paint counters in both runs | 110, 8, 190 | 110, 8, 190 |

### Final correction gate

Launcher checkpoint 33ab0c7 and pointer checkpoint 73556f5 are on
feature/network-authentication. Both `make regression ACCEL=tcg` and
`make regression ACCEL=kvm` ran to completion with exit status zero.
Each covered the standalone and failure boots, storage and database
replay, network traffic, transport faults, TLS rejection, authentication,
120 module checks, tenant isolation, session expiry, registry changes,
audit limits, concurrent service, presence, event replay, both launcher
sizes and the five-role GUI. A separate unknown station was refused.
The elapsed times from tenant submission to the administrator's updated
framebuffer were 0.53 s on TCG and 0.37 s on KVM in this run.

Local logs are in build/tcg and build/kvm as regression-post.txt,
stress-post.txt, pointer.txt and showcase.txt. The isolated GTK run
saved serial logs under each accelerator's showcase directory before
the headless tests reused the live filenames. The file
`build/repro-post.txt` records the clean-build comparison.
No QEMU, Xvfb or Openbox process remained after testing. The project
one-hour soak remains a separate final testing requirement.

## Development account tests

On 20 December 2026, the maintenance client authenticated through an
existing WS-02 identity on a staged copy of the four-guest server.
All 147 prior records matched byte for byte. The server appended 11
records, ending at 158. These covered startup, connection, sign-in,
five ACCOUNT mutations, session revocation, refusal of the old token
and disconnect. The six-guest deployment had no server disk yet, so
only its bootstrap and operator handout changed. The first real launch
will still create its volumes normally.

Independent comparisons verified the original CA files, all ten node
bundles and three existing workstation volumes. Both disabled rows
remained unchanged. All twelve account salts differed. The ten enabled
account verifiers matched their requested local inputs with Argon2id
at 19,456 KiB, two passes, one lane and 32 output bytes.

| Disposable guest test | Four VMs | Six VMs |
|---|---|---|
| TCG copies before publication, updated with the private input | 5 previous passwords refused, 5 new logins | 5 previous passwords refused, 5 new logins |
| KVM initialized fixtures with existing databases | 5 previous passwords refused, 5 new logins | 5 previous passwords refused, 5 new logins |
| KVM copies after publication | 5 invalid attempts refused, 5 successful logins | 5 invalid attempts refused, 5 successful logins |
| Concurrent authenticated sessions at the end of each run | 3 | 5 |

The graphical test clicked the native fields and button through GTK on
private Xvfb desktops. It checked the rejection notice, authenticated
role, synchronized workspace, framebuffer pixels, server session count
and persisted results for all ten attempts per profile. Three stations
reused two windows after logging out. The five-station test kept all
five users signed in. The test initially targeted the wrong QEMU
window, then encountered a missing window-manager active property.
Guest counters identified the first problem. The corrected driver
selects by station title, verifies the QEMU PID, raises the window and
checks X input focus before typing. Interrupted attempts are excluded.

The tests also covered missing, duplicate and exposed credential input,
profile locks, an incomplete second profile, interrupted publication,
launcher refusal until recovery and unchanged verifiers on a second run.
The role suite verifies that ordinary boots refuse APPLY_VERIFIER,
including an administrator without a staged batch. TCG and KVM both
passed the complete headless regression, including the 120 module
checks, lockout, disabled account, pinned TLS, registry, audit, replay,
launcher and five-user GUI tests. The updated images matched two clean
builds and both EFI payloads matched the standalone kernel and initrd.
Both accelerators also passed the pointer test and the six-window
launcher test using the new provisioning mechanism. Per-accelerator
logs are in desktop-accounts.txt.

Commands and dependencies are in the [network guide](NETWORK.md#development-passwords).
Local run logs include build/tcg/account-preview.txt,
build/kvm/account-synthetic.txt, build/kvm/account-verify.txt,
build/tcg/update-accounts.txt and regression-accounts.txt under each
accelerator directory. No password text is required in a tracked file.

## M5 entry checks on c26ff53

On 2026-12-20 the clean starting tree, main, v0.4.0-m4 and
feature/network-authentication agreed. No merge was needed.
With the local Xvfb environment loaded, ACCEL=tcg passed make -j8,
make regression, make pointer-test account-test, python3 scripts/launchtest.py
--gtk, make stress, make -j8 and make reproducible. See local
build/m5-baseline.log. This covers M1 through M4 including power cut,
chain corruption, exhausted audit storage, mTLS rejection variants,
enrollment, 120 role checks, missed events, both launch profiles and
five graphical roles. The stress images reached their three positive
markers in 27.89, 27.66 and 28.88 seconds. The normal kernel SHA-256
was 2df7f4ccc9676bd960fcdc2f7598cb23f2499e058aa300e8d44e7c8bff6e04a3.

KVM passed python3 scripts/accounttest.py --profiles private private-five
--credentials .demo-accounts on disposable snapshots, scripts/pointer.py
and scripts/launchtest.py --gtk. Both accelerators verified 1280 by 720
windowed, 1600 by 900 fullscreen, pointer restoration, PS/2 fallback
and five simultaneous GTK sign-ins. Each KVM profile copy recorded
five denied and five successful logins. See build/m5-base-kvm-gtk.log.

### M5 domain gate

ACCEL=tcg python3 scripts/domain_test.py passed eight disposable Core
boots. Verified unchanged sealed M4 prefix, refusal of a repeated ID,
unknown zone, wrong floor and inconsistent safety flags, interrupted
home write, WAL replay, 115 exact configuration records and idempotent
restart. No legacy account or enrollment bootstrap changes were needed.
The unmodified make database regression passed on TCG after migration support.

### M5 segmentation

TCG make networking passed including retransmission and the four-node
cluster. An initial implementation read an unused RDX on two-argument
SOCK_BIND, causing the socket probe to exit and its ownership assertion
to panic. Restoring the original argument count fixed both probes.
ACCEL=tcg python3 scripts/isolation.py verified a 32-byte challenge over
eth1, workstation mTLS with heartbeat, failed station access to 9000
and device-side TCP refusal on 8443. Both NICs ran in the same Core.

The complete KVM baseline regression and stress also passed (local
build/m5-baseline-kvm.log). Catalog and NIC tests used an independent
copy under build/m5dev to keep baseline inputs unchanged.

### M5 gateway

On TCG, scripts/gateway_test.py passed telemetry on 52 anchors, five
negative reports, four distinct incidents, stale and offline, restart
and verified hash-chain prefix after a second guest boot. Re-ran
scripts/isolation.py successfully with the authenticated parser.
Command authorization and workstation display are separate gates.

### M5 direct protocol gate

ACCEL=tcg python3 scripts/operations_test.py passed four independent
Ring 3 clients. Manager, Security, Facilities and Tenant received
115, 115, 91 and 63 plan items. Only manager and security obtained
frames. Security verified ACK, duplicate ACK and refusal of resolution
during an outage. The simulator saw exactly three requests, for anchors
11, 15 and 17, with confirmed, rejected and unknown results respectively.
A protected test fixture, unknown target, offline controller, missing
confirmation and unauthorized roles were refused. The independent log
scan verified counts and hashes. ACCEL=tcg make protocol roles passed.

### M5 client synchronization

TCG scripts/mall_sync.py with disposable four and six guest groups
passed. Fault event 186 reached three authorized caches 0.028 seconds
after the server serial marker in the four-VM run. Event 192 took
0.178 seconds with six VMs. Fault injection to cache took 0.456 and
0.415 seconds respectively. These are single samples measured on the
host before the new renderer. Facilities and Tenant had no camera
state and Tenant had no device states. Both administrator reconnects
required fresh authentication and recovered the missed forced-open
event and current bits.
The preexisting TCG GUI suite passed with the new network client.

### M5 command center and console

On TCG scripts/mall_gui.py ran four real guests with three interactive
roles. GTK clicks reached all floors, an actual shop, zone and camera,
and a door at 2x after pan. Scaled fullscreen located the same camera.
QEMU pixels changed on signal loss, restoration and subsequent frames.
All 384 sampled preview cells matched a simulator phase. Cancel sent
nothing. Confirm produced a single simulated lock and the manager
received the confirmed result. Security acknowledged the forced-open
incident, cleared the condition in the simulator, and resolved it.
A second boot retained the confirmed result and resolved incident after
login. Yuzu search and category filtering exercised the directory.
The interactive Security log recorded 64 key events, 90 pointer events,
448 paints and no dropped input in this run. A Core capture showed
2,133 reports, 23 camera frames/s over its sample, 53,815 free pages,
49,152 kernel heap bytes, 195 audit entries and three subscriptions.
See local build/m5-gtk2.log and build/tcg/center-*.

### M5 launcher gate

TCG scripts/mall_launch_test.py ran both actual groups on temporary
snapshots. All 158 original smaller-profile records and 44 original
larger-profile records remained byte-identical. Loss and forced-open
events, simulator stop, restart with a fresh challenge, launcher stop
and control-socket cleanup passed. No source volumes were booted.

### Registry administration and grid

The TCG direct protocol extension ran Administrator as the fifth
client alongside Security, Manager, Facilities and Tenant. The four
non-administrators were refused. Administrator suspended camera #12,
verified the loss of live frames, then resumed reports. Inspection
found two policy records. The TCG GTK run compared four distinct
synthetic images in the grid and verified paging. Both retained
the earlier assertions including the reboot check.

## M5 verification on ee7984a

The guest sources were identical in the two clean regression trees and
the working checkout. Both accelerators passed the [verification
sequence](../ENVIRONMENT.md#m5-verification) through the six-window
legacy launcher. Tests used temporary volumes. A separate run of
the account and launcher checks used copies of the issued profiles.

| Regression | TCG | KVM |
|---|---|---|
| UEFI server, workstation, invalid role and probe | Pass | Pass |
| Scheduler stress, 12,000 ticks | Pass | Pass |
| MallFS migration, interrupted writes, corrupt payload, recovery, exhaustion | Pass | Pass |
| MallDB replay, chain checks, full volume and enrollment | Pass | Pass |
| Network streams, TLS negative cases, authentication, lockout and expiry | Pass | Pass |
| 120 role decisions, cross-tenant checks, event replay and presence | Pass | Pass |
| Five native sessions, offline handling, reconnect and sign-out | Pass | Pass |
| GTK 1280 by 720, fullscreen 1600 by 900, edges, drags and PS/2 fallback | Pass | Pass |
| Account updates, five denials and five sign-ins at each group size | Pass | Pass |
| Four and six guest launch, exclusion, stop and restart | Pass | Pass |

Observed normal workstation login readiness was 8.39 s on TCG and
8.55 s on KVM. With the long scheduler test enabled, these times were
31.32 s and 29.07 s. These are single host-time samples. Builds in the
working tree and fresh source copies yielded these SHA-256 digests.

```text
2ad4be00ceadd701697c9217a8cc31425aefd8c32d7b463bcce260699250744e  mallos.elf
59ea9814adc2bbc34ec21097a24630916a1cba6685a0edf06e0d2ce0061ab69d  initrd.tar
b3e21e5169f32fb4c420efc1b1036d9d43de5929341947a864ea603fbee1a487  server.img
0f6921023552ca414443151d715b4ddbfe0623b5d1dc78d6918602ccee1c6cf2  workstation.img
```

### Native framebuffer and serial evidence

These are QEMU captures of the TCG GTK run. [Core](evidence/m5/core.png)
and [Command Center](evidence/m5/overview.png) show the same simulation.
The [tenant view](evidence/m5/tenant.png) omits operational telemetry.

- Inspect [parking](evidence/m5/floor-0.png), [ground](evidence/m5/floor-1.png),
  [first](evidence/m5/floor-2.png) and [second](evidence/m5/floor-3.png),
  [zoom and pan](evidence/m5/zoom.png) and [shop search](evidence/m5/directory.png).
- Compare [map fault](evidence/m5/map-fault.png) and [signal loss](evidence/m5/loss.png)
  with [restored preview](evidence/m5/cctv.png) and [grid](evidence/m5/grid.png).
- Follow [door #11](evidence/m5/doors.png) through [confirmation](evidence/m5/confirm-24.png),
  [Security result](evidence/m5/locked.png) and [Manager update](evidence/m5/manager-command.png).
  The subsequent [forced-open incident](evidence/m5/incident.png)
  remained open until [resolution](evidence/m5/resolved.png).

In the [guest serial extract](evidence/m5/synchronization.txt), Core
records request 196, observed state 197 and successful result 198.
Security and Manager applied version 198 with the lock bit set.
Incident 199 advanced through acknowledgement 200, physical restoration
201 and resolution 202. Tenant received no device state. The TSC clocks
belong to different VMs. Use sequence numbers to correlate these events.

The final sample in this capture shows 2,549 accepted reports, 1,174
frames and zero rejects. Core had 53,813 free 4 KiB pages and Security
had 58,822. Each reported 49,152 bytes of kernel heap in use, a
3,686,400-byte framebuffer and an equally sized backbuffer. Security
recorded 64 keys, 96 pointer events, 522 paints and no dropped input.

### M5 synchronization samples

The six-guest KVM test initially recognized a partial serial line.
The saved Core log contained the full event 192. The reader now waits
for the sequence and newline within the LAN deadline before timing
delivery. The reruns measured the following host wall times. The first
interval begins with the simulator fault request and includes waiting
for the next one-second report. The second starts when the test observes
the complete Core event. Both end when Administrator, Manager and
Security have applied the corresponding state version. These timings
include polling overhead and exclude subsequent framebuffer rendering.

| Accelerator | Guests | Event | Fault to three caches | Publication to three caches |
|---|---:|---:|---:|---:|
| TCG | 4 | 186 | 1.044 s | 45 ms |
| TCG | 6 | 192 | 0.972 s | 96 ms |
| KVM | 4 | 186 | 0.983 s | 54 ms |
| KVM | 6 | 192 | 0.985 s | 55 ms |

All four runs passed the two-second publication limit and the missed
forced-open recovery after reconnect. The six-guest runs also checked
that Facilities and Tenant had no camera state or camera event.

### M5 acceptance scenarios

Each row passed on TCG and KVM with the final guest binaries. The
integration components ran in stages. After the serial reader fix,
the synchronization and launcher tests ran again on both accelerators,
along with the KVM graphical and reboot checks.

| Scenario | Runtime check | Observed outcome |
|---|---|---|
| A · Normal operation | domain-test, m5-gui | 115 objects, 30 shops, 24 cameras, 28 doors, four distinct floors, zoom, pan, filters, shop and zone selection |
| B · Signal loss | gateway-test, m5-gui | Actual map marker changed, unavailable preview, incident, restored frames matching all 384 pattern cells and four distinct grid feeds |
| C · Forced door | gateway-test, m5-gui | Forced and held faults, duplicate suppression, ACK, refused early closure and resolution after clearing |
| D · Command | operations-test, m5-gui | Cancel transmitted nothing. One confirmed lock reached the simulator through Core. Refusal and timeout produced separate outcomes |
| E · Denial | operations-test | No dispatch for unauthorized, protected, missing, duplicate or offline targets. Only Administrator changed suspension. Facilities and Tenant could not view feeds |
| F · Device loss | gateway-test, mall-launch-test | Stale then offline, reconnect, active case retained, fresh challenge on simulator restart |
| G · Station loss | m5-sync | Fresh login, missed event replay, matching state and filtered delivery |
| H · Isolation | isolation-test | Core accepted Field on 9000 and mutual TLS on 8443. Both wrong-interface paths were refused |
| I · Recovery | domain-test, gateway-test, m5-gui | Injected storage error and replay, idempotent migration, preserved chain, confirmed lock result and resolved incident after reboot |

The gateway rejected five invalid reports covering unknown identity,
size and frame inconsistency, invalid authentication and replay.
The launcher tests preserved all 158 existing records for the four-VM
profile and all 44 for the six-VM profile on both accelerators. They
also exercised live controls, simulator stop and start, whole-group
stop and control socket removal. No deployed volume was used for I/O
by a test VM.

### Issued profiles under higher telemetry load

The final scripts/mall_profiles.py runs passed with a 250 ms simulator
interval. The counts below are Core samples during the test, so they
depend on elapsed time. Each row had zero rejected reports and zero
recorded input drops. All five roles authenticated at both sizes.
The four-guest group reused two stations after sign-out. The six-guest
group ran all five sessions concurrently.

| Accelerator | Guests | Reports | Frames | Camera 12 stale / offline / restored versions |
|---|---:|---:|---:|---|
| TCG | 4 | 6,607 | 2,996 | 341 / 342 / 343 |
| TCG | 6 | 6,579 | 2,984 | 227 / 228 / 229 |
| KVM | 4 | 7,047 | 3,197 | 341 / 342 / 343 |
| KVM | 6 | 6,631 | 3,005 | 227 / 228 / 229 |

The test verifies the calibration stripe in the GTK preview before
the outage, its absence while stale and [offline](evidence/m5/camera-offline.png)
and its return on [recovery](evidence/m5/camera-recovered.png). Camera
10 remained in signal loss. The two conditions were distinct. The
test checks the original database prefix after group shutdown.

An earlier KVM run overlapped other suites. During startup, seven
devices exceeded the offline threshold before their next report
arrived. Device 12 also went stale and recovered. The original test
misread this old transition as the injected outage. The final test
requires a new transition and the same version at Security. In each
final group only the two injected incidents opened. The effect of
host contention remains a [timing limit](KNOWN_ISSUES.md#historical-m5-operating-limits).

The local aggregate logs are build/m5-full-{tcg,kvm}.log,
build/m5-final-integration-tcg.log, build/m5-final-kvm.log,
build/m5-finish-{tcg,kvm}.log and build/m5-profiles-{tcg,kvm}.log.
The initial KVM integration log ends at the partial-line failure.
The finish logs contain the corrected synchronization and remaining
checks. The project-wide one-hour soak is still outstanding.

## M6 entry checks on M5 guest revision 0faaa9e

Ran the ENVIRONMENT.md M5 sequence on TCG and host KVM using separate
build trees. Scheduler stress, regression including GUI, pointer-test,
account-test and launchtest.py --gtk passed on both. The M5 integration
components passed through m5-gui. mall-launch-test failed for the issued
six-guest profile on both. Its 384-record prefix already included open
incidents 360 and 364. The simulator caused state changes at 495 and
497 on those cases, correctly suppressing duplicate opens. Updated the
test oracle to require either a new case at the transition sequence
or the exact outstanding case from the prefix. Matched new scoped events
by sequence in mall_profiles.py. Both previously failing launcher runs
then passed including simulator restart and intact 158/384 record prefixes.

| 250 ms / five roles | Reports | Frames | Input drops | Rejected |
|---|---:|---:|---:|---:|
| TCG four | 6891 | 3127 | 0 | 0 |
| TCG six | 7359 | 3344 | 0 | 0 |
| KVM four | 6424 | 2914 | 0 | 0 |
| KVM six | 6840 | 3105 | 0 | 0 |

Each build agreed with two fresh builds. Both produced server image
SHA-256 b3e21e5169f32fb4c420efc1b1036d9d43de5929341947a864ea603fbee1a487
and workstation image 0f6921023552ca414443151d715b4ddbfe0623b5d1dc78d6918602ccee1c6cf2.
Local logs are build/m6-base-{tcg,kvm}.log and build/m6-resume-{tcg,kvm}.log.

In a separate six-guest TCG sample with five TLS peers at the login
screen, the first 52 transitions took 2093 ms from simulator startup.
Ten alternating loss/restore injections reached the Core serial log
in 51–112 ms. Maximum camera 10 sample interval was 256 ms, sampled
host TCP send queue before each burst was empty, no devices went stale.
Over seven seconds Core QEMU used 18.14% of one host CPU and 350096 KiB
RSS, the other five 5.71–7.00% each. This short sample overlapped
regression work. See build/m6-measure-before.log.

### Boot scheduler regression during launcher verification

KVM roles-check-3 halted at the starvation assertion after fair-service
counts 410, 400 and 394. The serial evidence is in the local
build/m6-admission-panic.log. The runner now installs its test threads
and levels atomically with respect to the tick interrupt and checks
boost alignment. No scheduling algorithm or acceptance threshold changed.
The targeted six-VM roles test measured a 64-tick boost wait on all
twelve boots across TCG and KVM. All 120 permission checks passed per
run. With make stress the server, workstation and probe markers were
30.76, 29.72 and 29.87 s on TCG and 28.95, 30.11 and 28.75 s on KVM.

The complete make regression sequence then passed on both accelerators
(build/m6-reg2-tcg.log and build/m6-reg2-kvm.log). The TCG build matched
two fresh builds. All boost waits sampled from the regression serial
logs were 64 or 65.

### M6 independent workstation lifecycle

The initial reproducer on 0faaa9e lost all four guests on an Alt+F4
to WS-02. The new scripts/lifecycle.py drives actual QEMU GTK windows
on a dedicated Xvfb display. It checks each PID against the launcher's
children, opens two authenticated sessions, closes WS-02 and waits for
Core stale, offline and one surviving session. New camera and door
events must reach WS-03. Restart checks the same disk inode, private
bundle, IP and MAC, another successful login, current device state
and duplicate rejection. All windows except Core are then closed
sequentially. Reports continue with zero stations. WS-03 is restarted
and the Core workstation NIC is disconnected, then restored in QEMU.
The two processes stay up. Finally Core window closure must reap all
remaining children and remove temporary storage and control sockets.
The same media must boot, stop with its Make target and preserve the
complete verified audit prefix. The test never boots the original disks.

Six-guest TCG QEMU captures show [one station absent](evidence/m6/lifecycle-5-offline.png),
[the restored sessions](evidence/m6/lifecycle-5-recovered.png),
[Core link loss](evidence/m6/lifecycle-5-link-down.png) and
[secure reconnection](evidence/m6/lifecycle-5-link-restored.png).
The linked captures were refreshed on the M6 image. The host
WSLg compositor was not driven directly.

Both accelerators also passed scripts/profile_isolation.py with ten
concurrent guests. Stopping the four-guest group preserved all six
other PIDs and the other simulator. A new forced-door incident was
committed and both databases passed independent hash-chain inspection.

The final TCG and KVM runs passed both lifecycle sizes, pointer-test,
account-test, launchtest.py --gtk, mall-launch-test and reproducible.
See build/m6-reg-tcg.log and build/m6-reg2-kvm.log. The two independent
clean builds per accelerator matched, with server c10f1ae65104a0f5c5b7f0a604bd801b38578f7b7d7af0f613d411279de21506
and workstation aa486d754640129fb0183eeb9c0f35c88bb888277ea9d506d3712c013395562e.

### M6 facility catalog

After the lifecycle checkpoint 24c664c, built make -j8 images. Ran
`python3 scripts/area_test.py` followed by `make domain-test database`
with ACCEL=tcg and ACCEL=kvm. Each run prepared disposable v1 copies
from both issued deployments and verified the 275 and 437 record
prefixes after the initial v1 boot. Bad adapter, wrong zone and
duplicate ID failed without changing the log. A failed home write
produced a real journal replay. All 24 rows matched the input bytes,
one seal was present and reboot appended only STARTED. Downgrade
was refused. Both original v1 domain and database regression tests
passed. See build/m6-area-{tcg,kvm}.log. This establishes the
catalog only. It does not exercise M6 telemetry.

### M6 energy and telemetry

Ran `python3 scripts/energy_test.py` twice with `make gateway-test
operations-test` between runs on each accelerator after batching.
The simulator sent authenticated reports at 250 ms intervals. All
five guest roles exercised GET_ENERGY. Three read data and verified
every integral. Security and Tenant received FORBIDDEN for live and
historical common-area measurements. One calibrated TCG window gave
40000000 watt-ms for 40 intervals at 4000 W. A KVM window gave
39000000 for 39. Warning, abnormal, recovery, invalid, duplicate,
out-of-order, epoch reset, stale, offline and restored inputs ran
through the real field NIC. Core correlated one case, preserved the
audit prefix and replayed the retained buckets on reboot. Rechecked
area_test.py and make storage on both accelerators. No full ring
wrap test yet. No native charts at this checkpoint.

The original overloaded TCG run failed the live availability assertion.
Across five simultaneous password verifications the report count rose
from 11156 to 11204. 52 devices went stale. The first batched TCG
run went from 8740 to 9804 across its login samples. These intervals
differ in length, so this is not a throughput ratio. Both repeated
TCG and KVM runs had zero unintended stale transitions. Only the
deliberately disconnected meter 116 went stale then offline. Host
contention remains a risk. Logs are build/m6-before-auth-burst.log,
build/m6-after-auth-burst-{tcg,kvm}.log and build/m6-batch-{tcg,kvm}.log.

## M6 controller service

With ACCEL set to tcg and kvm, ran python3 scripts/control_test.py
and make operations-test gateway-test. Both passed. Four concurrent
guest test clients and a fifth on reboot exercised 11 durable requests
and 11 outcomes. Light 117 went through 100, 42, off, scheduled 63
and scheduled off. Both template starts progressed to completion.
Tests covered missing confirmation, wrong role, invalid inputs,
duplicates, protected and offline zones, refused and silent endpoints,
correlated incidents, reconnect, rule replay and no duplicate execution.
M5 operations and all 52 legacy devices also passed. These are service
tests with synthetic field endpoints. Native M6 controls remain pending.
The subsequent python3 scripts/energy_test.py regression also passed on both.

## M6 directory service

Ran python3 scripts/directory_test.py and python3 scripts/area_test.py
under TCG and KVM. All five roles read 30 listings. Only management
and the assigned account saw the first tenant ID. A tenant changed
its own public contact and could neither change status nor edit another
listing. Management updated hours, status and contact. Invalid hours,
unauthorized and stale writes were rejected. Reboot retained exactly
30 initial listings and two edits. Four- and six-guest profile copies
preserved their respective 275- and 437-record v1 prefixes, rejected
invalid anchors and downgrade, and resumed after a disk write fault.
The make domain-test events regressions passed under both accelerators.

## M6 inventory service

Both ACCEL=tcg and ACCEL=kvm passed python3 scripts/inventory_test.py.
The two simultaneous unit 1 clients submitted a common seed version.
One won and the other got CONFLICT. Quantity changed from 20 to 21.
Two different principals used the same SKU in different units. The
second principal could not read the first book or movements, make any
of the five mutations against it, subscribe globally or see another
unit's private events. The admin could not query inventory or receive
it via global sync. Audit reads returned private slots with only a time,
sequence and generic label. Tests also verified price, name and SKU
data, duplicate SKU and invalid input rejection, quantity bounds,
threshold change, low, replenishment, empty, zero-stock archive, reboot
and the hash chain. The extended rerun filled all 64 slots and checked
a controlled 65th failure, existing quantities and movement retention.
The directory test and make roles events audit also passed on both,
including 120 role checks and a full-volume refusal. The extra
capacity and redaction checks ran in build/m6-stock-more on a copied
tree, with the tested sources brought back to the branch.

## M6 activity queries

With ACCEL=tcg and kvm, python3 scripts/activity_test.py replayed a
signal loss and abnormal load across Core reboot. Five guest clients
verified decreasing page cursors, scope, presence visibility, invalid
cursors and tenant refusal. python3 scripts/control_test.py passed
again on both. Used the copied tree build/m6-activity for isolated
test runs. No graphical reporting claim at this checkpoint.

## M6 MallShell pages and energy

python3 scripts/mall_sync.py --extended passed at four and six VMs
on TCG and KVM, including authorized replay after a real link outage.
From Core camera fault publication to all three authorized caches,
four guests took 44 ms on TCG and 118 ms on KVM. Six took 182 ms
and 24 ms respectively. End to end, including the simulator, the
same runs took 227, 262, 962 and 713 ms. These are individual runs.

python3 scripts/m6_gui.py energy passed twice per accelerator on
GTK under Xvfb. Tested line and bar pixels, the floor and range
controls, abnormal load, meter disconnect and the linked map. The
second pass used bounded incremental backfill. See the native TCG
captures in evidence/m6/m6-{energy,history,abnormal,energy-offline}.png.
The full python3 scripts/mall_gui.py regression passed on both accelerators.

## M6 controller screens

With the test X11 environment, python3 scripts/m6_gui.py controls
passed under TCG and KVM on the corrected build. A preset and three
slider positions produced no network change before confirm. Cancellation
sent nothing. An administrator chose 42 percent, then scheduled 42
and off via the UTC demo window. An independent manager saw the
state and timer. Both received the PA template 2 progress event before
completion. The simulator observed precisely three lighting requests
and one announcement. GTK captures under evidence/m6 include lighting,
brightness, schedule, pa, announcement and pa-history.

## M6 tenant screens

python3 scripts/m6_gui.py inventory passed under GTK on TCG and KVM
with two sessions for the same tenant and a separate manager. Actual
key and pointer events opened the public contact editor, created NEW1
at PKR 250.00, edited its threshold to four, removed six of ten units,
restored five and searched for the product. The rendered status was
amber at four and green after replenishment. Both tenant sessions
received the private changes. The manager received none. See
evidence/m6 for the directory, product, movement and alert captures.

## Native reports

Compiled tests/reports.c with clang -std=c11 -Wall -Wextra -Werror
-fsanitize=address,undefined -Iuser -Ikernel/include. The workstation's
actual calculation routine included the 20-second boundary, excluded
older and future times, summed 160000000 watt-ms over the covered
loads, identified a 7000 W simultaneous peak and excluded the
incomplete point. The in-memory fixture crosses slot 360. This is
separate from the on-disk energy recovery test.

Under TCG and KVM, python3 scripts/m6_gui.py reports exercised ten
operational views, severity, zone, floor, device and period controls.
The operations capture shows 79 events including the two injected
incidents. python3 scripts/m6_gui.py inventory also passed again,
including the three private report types. Operational and inventory
authorization tests are described above.

## M6 map and scrolling

python3 scripts/m6_gui.py layers and make pointer-test passed on
TCG and KVM. Selected meter 116 before and after zoom and horizontal
pan, light 117 and PA 118 by layer, then navigated from the incident
layer back to Energy. A GTK wheel event moved the shop list seven
positions and Page Up restored the first page. Checked windowed and
fullscreen cursor placement, field editing, login and relative PS/2
fallback. See evidence/m6/m6-map*.png.

## M6 gateway timeout sweep

During a KVM run of scripts/activity_test.py after adding the
administrative page test, check clients 2 and 3 stopped with status
95 at the unexpected history rollover assertion. The captured server
log in build/m6-member/build/kvm/activity-server-1.log had 76 expected
startup invalidations. Committing the first 53 FRESH transitions took
long enough that the timeout loop immediately marked those same 53
devices LATE. A subsequent poll had 117 valid reports and 517 journal
rows, rising to 530 after draining the queued reports.

After taking one monotonic time at poll entry, both TCG and KVM
replays in build/m6-sweep showed 76 startup invalidations and zero
additional stale or offline transitions after the challenge.
scripts/activity_test.py now asserts that invariant. Reran
scripts/energy_test.py and scripts/gateway_test.py on both accelerators.
The deliberately disconnected meter still crossed LATE at 1000 ticks
and DISCONNECTED at 3000 ticks, then recovered. The M5 gateway checks
including malformed, duplicate, timeout and recovery cases also passed.

### Role dashboards and administration

Both TCG and KVM passed scripts/m6_gui.py dashboards on six disposable
VMs. The test opens the five role views, reads the administrator audit
log, revokes and re-enables a station and disables a user through the
native confirmation forms. See evidence/m6/m6-dashboard-*.png and
m6-{audit,accounts,stations}.png. scripts/activity_test.py verified
GET_MEMBERS directly with each role. All three registry regression phases
passed independently on both accelerators after two combined runs were
interrupted by SIGTERM.

## Six-VM load and recovery

Ran scripts/mixed_test.py in private GTK displays under TCG and KVM
with five signed-in roles and 250 ms field updates. The test keeps CCTV
live while Manager opens energy, Facilities dims and schedules zone 117,
Administrator sends template 1, and Tenant removes 18 units. It checks
the exact simulator command lists, private alert scope, meter incident,
no unplanned late reports during the operations, and 76 online endpoints
with no pending command after reconnecting 116–118. On reboot it reads
the incident, schedule, energy replay and private low-stock state through
new sessions and verifies the original journal prefix. See the
[Core capture](evidence/m6/m6-core.png).

| Sample after all logins | TCG | KVM |
|---|---:|---:|
| Measured host seconds | 49.20 | 47.95 |
| QEMU CPU seconds per second | 1.42 | 1.48 |
| Sum of process RSS in MiB, start to end | 2323 to 2325 | 2152 to 2154 |
| Reports received in sample | 14214 | 13843 |
| Frames received in sample | 4512 | 4392 |
| Rejected reports | 0 | 0 |
| Peak sampled queued bytes / subscriber lag | 280 / 0 | 368 / 1 |
| Max successful journal write / gateway pass, guest ms since boot | 6 / 132 | 70 / 544 |
| All three late / offline / restored, host seconds from cut | 2.07 / 6.92 / 7.07 | 1.89 / 5.92 / 6.24 |

Restoration began immediately after observing all three offline. The
console sampled one process and four threads. TCG showed 53609 free
4 KiB pages, 49152 heap bytes and 32748 free volume blocks at capture.
ELF text, data and BSS together total 1987280 bytes in Core and
1258536 in MallShell, excluding stacks, mappings and dynamic growth.
RSS includes shared mappings per process. These short samples cannot
exclude long-run leaks. The full make regression sequence passed with
these guest images on both accelerators.

### Deployment controls after d991cc2

Both ACCEL=tcg and ACCEL=kvm passed scripts/mall_launch_test.py at
four and six guests. The tests check bad device kinds, real control
socket commands, camera loss and restore, a forced door, a 16.5 kW
meter peak, three endpoint outages and restorations, separate simulator
restart, group stop and audit chain verification. Prefix lengths were
158 and 384 records before any migration. Both area_test.py runs
also passed with the original 275 and 437 record v1 fixture prefixes
after setup. The different counts include the v1 seeding and startup
steps of the schema test.

### Regression on the final guest images

Both accelerators passed make regression, make stress (12000 ticks),
domain-test, isolation-test, gateway-test, operations-test, m5-gui,
m5-sync and mall-launch-test. M1 through M3 covered boot, isolation,
faults, input, graphics, IPC, synchronization, negative tests and
filesystem recovery. M4 covered sockets and network protocols, TLS,
roles, expiry, audit, registry, replay, connection loss and launchers.
M5 included both NICs, cross-interface refusal, 52-device legacy
telemetry, exact camera pixels, protected target denial, forced doors,
case resolution and reboot. Three authorized M5 workstations received
the committed camera transition in 57 ms and 50 ms for four and six
TCG guests. KVM measured 24 and 21 ms respectively. The complete
simulator-to-cache times were 504, 351, 1039 and 985 ms. The M6
extension measurements are recorded separately above.

Multiple overlapping test groups caused substantial host I/O stalls.
The original area fixture stopped in OVMF and separate gateway and
launcher attempts logged VirtIO block timeout lba=0 type=4 before
MallDB refused service. In one TCG graphical run, the Core logged
a stale workstation and a door state change between review and
confirmation. The command returned CONFLICT (11). The KVM lifecycle
harness also received a nonzero launcher status after a Core close
without retaining the error detail. The harness now prints launcher
diagnostics on failure. A competing copy attempt was refused by the
profile lock. These failed attempts do not count as passes.

Rescheduled the overlapping suites in smaller batches with TMPDIR
on local tmpfs for disposable QEMU disks. The guest VirtIO driver,
MallFS transaction and replay checks, deadlines and assertions were
left intact. The earlier successful full regression and mixed workload
also exercised host disk backed copies. Retain the one-group-at-a-time
recommendation for interactive use. The bounded failure paths remain
necessary when the host cannot complete a synchronous flush.

The report fixture passed under ASan and UBSan. make reproducible
matched two independent fresh builds. The clean regression copies
and working tree produced these same images.

| Artifact | SHA-256 |
|---|---|
| mallos.elf | 8a8ca08a8403c26fa392eb3ffd1177fea0eab6fb1dd9726fc2637850052193ae |
| initrd.tar | 0029992c23bb9e797ed6d330f9bcaf58f3b7edece7b582bc0de2b3e2d87341d0 |
| server.img | a1db91e86119b7725ba10948eee16af54cb15e659d223c08f2dabeb144809954 |
| workstation.img | 79fda25e9b098b03db502c571b044c0b6e42d8c48b8639f9af1e591540b0d408 |

### Lifecycle and issued profiles on schema 2

The graphical lifecycle tests passed at both sizes under TCG and KVM.
The updated TCG screenshots show the extended console with 76 endpoints
while one station is absent and after reauthentication. With five
enrolled stations, the offline capture shows four online and one
session. Core retained the peer's session and processed new faults.
Tests also verified zero stations, a second restart, loss of the
workstation link, reconnection, Core window closure, relaunch, explicit
stop, disk prefix and removal of child PIDs, control sockets and
temporary runtime directories.

scripts/mall_profiles.py opened the five GTK roles on copies of each
issued deployment. At four VMs it reused two stations after logout.
The six-VM runs held all five sessions simultaneously. All four runs
verified the exact new signal event in the permitted clients, excluded
other roles, checked camera pixels through late, offline and restored
states, and preserved the audit prefix.

| Acceleration and guests | Reports | Frames | Rejected | Dropped input |
|---|---:|---:|---:|---:|
| TCG four | 10995 | 3415 | 0 | 0 |
| TCG six | 10311 | 3200 | 0 | 0 |
| KVM four | 9780 | 3032 | 0 | 0 |
| KVM six | 10692 | 3321 | 0 | 0 |

### Final input, account and group checks

The final TCG and KVM runs passed scripts/pointer.py in windowed
1280×720 and fullscreen 1600×900 modes. The tests check cursor tip,
corners, edges, text replacement, password masking, activation,
login and native navigation. The fallback PS/2 capture moved by
(+40,+10). scripts/launchtest.py --gtk exercised the six-window
network-only profile, five simultaneous distinct roles and stop-five.
scripts/accounttest.py with the local private input passed interrupted
publication, salt uniqueness, idempotence, lock refusal, existing
identity and prefix checks. Four- and six-VM graphical account checks
each matched five denied and five successful sign-ins to the audit
records. A combined KVM run ended with SIGTERM during account testing.
Verified no surviving test guests, removed its disposable keys and
reran the account suite successfully on its own.

On schema 2, scripts/profile_isolation.py passed with ACCEL=tcg and
then ACCEL=kvm. Each run held ten QEMU processes. Stopping the
four-VM group left the six-VM child set unchanged. The surviving
simulator's new door incident was committed and both groups cleaned
up. Thirty make dry-run control mappings also matched the typed
simulator parser for the first and last area in the selected profile.

### Native screens on the final images

All six scripts/m6_gui.py scenes passed again on the final TCG and
KVM images. These cover energy, controls, inventory, reports, layers
and dashboards. The M6 report links 42 actual 1280×720 guest
captures, including the refreshed TCG screens. Each capture's PNG
chunk CRC and all report links were checked locally.

The final scripts/mall_sync.py --extended runs delivered a new
camera event, verified scope, interrupted an authenticated station,
committed a door incident, restored the link and checked missed
event replay after a fresh sign-in. Times are single host-clock
observations and include the slowest of three authorized clients.

| Profile | Core publication to caches | Fault injection to caches |
|---|---:|---:|
| TCG four | 186 ms | 728 ms |
| TCG six | 64 ms | 878 ms |
| KVM four | 26 ms | 520 ms |
| KVM six | 114 ms | 950 ms |

### Direct service checks on the final images

Both accelerator runs passed the area, energy, control, directory,
inventory and activity service suites. One combined TCG command was
terminated by SIGTERM during directory replay. Verified the child had
exited, cleaned the disposable test directory and repeated directory,
inventory and activity on separate fresh volumes. The rerun passed,
including the two-unit isolation, concurrent update, capacity,
audit redaction, strict pagination and reboot cases. Earlier cases
and expected values are recorded in the subsystem sections above.
After the last suite there were no QEMU, private Xvfb or Openbox
test processes or temporary gateway keys left on the test host.

## M7 entry at 972703a

Run `ACCEL=kvm python3 scripts/display_latency.py` and repeat with
tcg in the graphical test environment. Two disposable QEMU guests,
GTK on private Xvfb, 250 ms simulator period. Start the station after
Core has reported endpoint 139. Compare the full 240 by 39 title region
to a previously captured reference for each destination. Time from XTEST
button injection through matching QEMU PPM capture, 12 alternations
between Overview and Floor map. Includes polling and monitor overhead.
Other regression guests were running. These are end-to-end samples,
not render-only frame times. [Original captures](evidence/m7/before/).

| Accelerator | Station launch to secure | Median | Range | Final paints | Free pages | Kernel heap bytes | Dropped input |
|---|---:|---:|---:|---:|---:|---:|---:|
| KVM | 7.585 s | 38.8 ms | 37.2–46.1 ms | 222 | 58664 | 49152 | 0 |
| TCG | 8.067 s | 59.2 ms | 44.1–61.5 ms | 222 | 58660 | 49152 | 0 |

Both returned 44 keyboard and 42 pointer events, 3,686,400 bytes each
for the framebuffer and software backbuffer, and no open descriptors.

### M6 baseline on host KVM

All ENVIRONMENT.md M6 targets passed with the original M6 binaries.
After the [snapshot fixture correction](PROJECT_LOG.md#baseline-migration-fixture-after-2a35646),
ran m6-services through profile-test individually following the successful
lifecycle test. The original combined run had stopped in area_test.
Regression login readiness was 6.03 s. The stress images passed and
normal images were rebuilt. Verified Xvfb windowed and scaled fullscreen,
PS/2, account changes on copies, four and six GTK guests, all M5 tests,
all M6 service and screen suites, station closure, recovery, Core close,
scoped synchronization and two-group isolation. Issued-profile copies
received 9,704 and 9,399 field reports with zero dropped input. The
extended four and six guest events took 19 and 29 ms from publication to
the third authorized cache, 450 and 1,012 ms including injection.
Mixed six-guest operation ran 46.76 s, consumed 0.51 QEMU CPU cores
and sampled summed RSS of 2,103 then 2,104 MiB. Field reports grew
from 6,688 to 20,303 with zero rejected. Mixed restart verified the
audit prefix. Current images and two fresh builds were identical.
This short workload does not count toward the M7 soak.

### M6 baseline on TCG

The full sequence in ENVIRONMENT.md passed, including the corrected
m6-integration, graphical checks, negative cases, stress and two clean
rebuilds. Login appeared in 6.98 s. Profile copies produced 9,475 and
9,703 reports and zero dropped input. Four and six VM extended sync
took 156 and 41 ms from publication to the third authorized cache,
1,068 and 904 ms including injection. Mixed operation ran 48.30 s,
used 0.69 QEMU CPU cores and sampled RSS of 2,273 then 2,276 MiB.
Reports rose from 6,916 to 21,060 with zero rejected. Reboot and
audit-prefix verification passed. These runs used private Xvfb.

### Typography

Built separately to keep the concurrent TCG baseline unchanged.
An initial name collision between screen size and the face dimensions
was corrected. Both KVM and TCG passed make test, including guest
advance, wrapping, clipping, selection, mask and bounded input tests.
Login ready in 6.48 and 7.33 seconds respectively. Both observed 110
keys, 8 pointer events, 190 paints and no dropped input.

### M7 controls, splash and login

Guest draw probes under TCG checked 40 icon bounds, coverage, packed
colour interpolation, clock easing endpoints and midpoint, reduced
motion, switches, slider limits and rounded dialog corners. Restoring
the parent panel before each field draw resolved a mismatch on the
original exact-image check for text insertion and deletion. The
first-boot checks still match role, status and ticks. The invalid role
and damaged initrd paths retained the red panic banner. The new mark
and gradient changed the two corresponding login sample locations or
colours. Extra checks compare password-region pixels before, during
and after a hold on the eye control with dummy test input.

TCG passed make test, negative, pointer-test and gui during this work.
After fractional coverage was added to the ribbon, test and
display_latency passed with a 58.5 ms median and zero dropped input.
See [boot](evidence/m7/boot.png) and [login](evidence/m7/login.png).

### First interactive twin after c26e1fb

On GTK under Xvfb, KVM passed the initial camera and projection test.
TCG showed rotation but had not processed release by the drag assertion.
The last sample showed 17 pointer events and zero dropped events. Fixed
the inner raster loop with 4-bit subpixel integer edges and an unsigned
depth representation. Cached the scene separately from volatile status
and video overlays. The same TCG drag assertion passed with yaw 76 and
tilt 50. Pan moved by 70 and 34 pixels. Zoom reached 66 percent and
the gap reached 152. The guest allocated 3,575,808 bytes once and built
434 solids across four floors. make raster-test passed again under
address and undefined behaviour sanitizers.

Run `ACCEL=tcg python3 scripts/twin_test.py`. The extended TCG test
verified the [whole site](evidence/m7/twin/building.png),
[rotation](evidence/m7/twin/rotated.png), pan, wheel zoom,
[separation](evidence/m7/twin/exploded.png), [ground](evidence/m7/twin/ground.png),
[shop 31](evidence/m7/twin/shop.png), [camera 41](evidence/m7/twin/camera.png),
[lost signal](evidence/m7/twin/incident.png), [meter 122 under load](evidence/m7/twin/peak.png),
[controller 123](evidence/m7/twin/lighting.png), orthographic projection
and return to 2D. These captures precede final optimization. The frame
log includes idle time between inputs and is unsuitable as an FPS benchmark.

### Interactive orbit after 34f01b7

Both accelerators passed scripts/twin_test.py with the extended
picking and overlay assertions. The separate scripts/orbit_test.py
used Core and two signed-in workstations under 250 ms simulated
telemetry. First rotate one view while the second remains open, then
overlap two eight-guest-second orbits at each detail setting. One
trial per row. The application counts new scene renders and measures
the raster step using its 500 Hz clock. Host time starts on observation
of the serial begin marker after XTEST click and ends on reading the
end record. This can miss part of the first frame. Rates are approximate
application throughputs and do not measure physical screen refresh.

| Accelerator | Active | Detail | Frames | Host seconds | FPS | ms/frame | Guest raster mean/max ms |
|---|---|---|---:|---:|---:|---:|---:|
| KVM | WS-02 | Full | 244 | 7.923 | 30.80 | 32.5 | 7.03 / 16 |
| KVM | Both, WS-02 | Full | 245 | 7.925 | 30.92 | 32.3 | 6.56 / 14 |
| KVM | Both, WS-03 | Full | 245 | 7.921 | 30.93 | 32.3 | 6.68 / 16 |
| KVM | Both, WS-02 | Performance | 246 | 7.928 | 31.03 | 32.2 | 5.32 / 12 |
| KVM | Both, WS-03 | Performance | 246 | 7.930 | 31.02 | 32.2 | 5.29 / 12 |
| TCG | WS-02 | Full | 169 | 9.051 | 18.67 | 53.6 | 36.15 / 54 |
| TCG | Both, WS-02 | Full | 153 | 9.058 | 16.89 | 59.2 | 40.10 / 58 |
| TCG | Both, WS-03 | Full | 167 | 9.135 | 18.28 | 54.7 | 35.88 / 50 |
| TCG | Both, WS-02 | Performance | 197 | 9.225 | 21.35 | 46.8 | 27.91 / 40 |
| TCG | Both, WS-03 | Performance | 209 | 9.373 | 22.30 | 44.8 | 25.58 / 34 |

No nonzero input-drop sample was observed. Both runs verified all
76 devices online and reloaded performance mode and the default
3D preference after reboot. Full detail remains default for KVM.
Performance mode removes thin trim and furnishings to reduce work.

On the preference revision both TCG and KVM passed make regression
(including storage recovery, negative cases and isolation), shell_test
and twin_test. make reproducible matched two fresh builds. On WSLg
display :0, KVM gtk_display.py verified the visible QEMU window by PID
and title, a secure connection and the guest login framebuffer. Only
the private Xvfb sessions used automated desktop input and fullscreen.

### M7 larger display

ACCEL=tcg and ACCEL=kvm python3 scripts/hd_test.py passed on disposable
1920 × 1080 boots. The test checks Core and workstation PNG dimensions,
sign-in, navigation, camera 41 picking, fullscreen to 2160 × 1260,
return and logout. A first KVM run exceeded 145 s before TLS under
high host I/O pressure. The unmodified test passed both in tmpfs and
on ordinary disposable disk images once pressure eased. KVM pointer-test
also passed at the default resolution with fullscreen and PS/2 fallback.

### FR-07 camera audit

KVM and TCG passed make operations-test and make m5-gui. Four
subscription starts still produce four WATCH audits. Two additional
grants for slot zero came from Security and Administrator. MallFS
metadata, the data block checksum, record chain, camera, user, station,
SHA-256 digest and all 384 pixels were checked independently. All three
other roles were denied. Missing confirmation and targeting a door
failed. GTK exercised cancel and confirmed export, then Core replayed
the augmented chain and the incident resolution.

### Diagnostics and expanded picks after f25a333

The [console](evidence/m7/diagnostics.png) shows four ready counts
beside process, thread, context switch, memory and network counters.
Both accelerators passed make test, including the reserved file
denials, and twin_test. The initial fixture mistook the atrium surface
at 476,437 for the floor. Kept that point for zone 27 and targeted
the exposed edge at 660,510 for floor 23. Door 42 and speaker 124
were picked without issuing commands. Shop selection survived switching
to all floors and separating them. After logout and tenant login, the
same station had no camera pin or restricted layers. One allocation
only, 7,262,208 brk bytes total at 720p and zero drops on the final
TCG sample. See the [concept matrix](OS_CONCEPTS.md).

### Native scheduler lab

After 12cb963, both ACCEL=kvm and ACCEL=tcg passed make scheduler-lab
and make test. See [methods, charts, job data and comparison](SCHEDULER.md).
The supervisor verified heap recovery for every batch. The driver
checked delivered service, response, wait, makespan, FCFS order, RR
quantum and the equal-job feedback wait bound over 18 fresh boots.

### Allocation and session stress after 97b5b55

make raster-test passed Clang ASan and UBSan including invalid extents
and oversized radii, viewport and scale. Both accelerators passed
make test, negative and recovery. The guest graphics probe leaves
one page of its 16 MiB quota, then calls the actual scene allocator.
A partial failure exposes neither colour nor sample pointer. A retry
fails, GROW returns NO_MEMORY and a 2D rectangle still presents.
The last page remains process-owned until exit because GROW has no
shrink operation. Further retries allocate nothing.

Both ACCEL values passed python3 scripts/resource_test.py in one
uninterrupted workstation process per run. Six signed-in sessions,
18 cycles with floor selection, audited camera viewing, rotation and
zoom, six report queries and logout. Every post-logout sample matched
within each run. The kernel heaps were 49,152 bytes each. Workstation
and Core brk growth was 7,262,208 and 23,609,344 bytes respectively.
Their file descriptor counts were 0 and 2 and socket counts 1 and 4.
The free page pair was 57,771 and 53,613 on TCG and 57,775 and
53,617 on KVM. No channel, message or shared map remained in use.
No input drops or station restarts. The audit verifier matched all
six sign-ins and sign-outs and 18 camera starts.

## M7 final regression on b4be6f2

Runs started on 28 December 2026 at 11:41:57 UTC (KVM) and 11:42:03
UTC (TCG). They used separate build trees, private X servers and
disposable volumes. The TCG tree took locked snapshots of the two
stopped issued profiles. Stages and timestamps are in
build/m7-final-{kvm,tcg}/progress.txt. SIGTERM from the owning Python
driver during teardown is expected. A dead VM during a scenario is a
failure. Accelerator comparisons under this load include host contention.

### Failure injection and protection

| Exercise | Result on KVM and TCG |
|---|---|
| Boot and protection | Both role images reached serial and framebuffer checks. The invalid role and corrupt archive took expected rejection paths. The guest boot checks covered privilege faults, pointer, resource ownership, capability and IPC cleanup. |
| Storage and audit | Power cut after log commit, injected media read error, interrupted database home write, exhaustion and corrupted disposable records passed recovery or refusal assertions. Full storage blocked unaudited actions. |
| Network | ARP, ICMP, UDP, TCP retransmission, socket ownership, EOF and timeout checks passed. A disconnected station aged out while its peer remained active. Reauthentication and private event replay passed. |
| Identity | Negative TLS cases included issuer, expiry, name, pin and tamper. Invalid logins, throttling, disabled users, logout, idle and absolute expiry, old tokens, enrollment and revocation were exercised. Five roles completed 120 module checks. |
| Password changes | Fresh profiles and separate snapshots of both issued profiles passed staged publication, private input, idempotence, distinct salts, old audit prefix and unchanged identities. Each profile produced five graphical denials followed by five successful logins with matching audit results. |
| Input | Both accelerators passed the 12,000-tick stress boot, interactive login, 1280 × 720 window, 1600 × 900 fullscreen, edges, pointer restoration and relative PS/2 fallback. Both returned to the original binary hashes after stress. |
| Field isolation | The dual-NIC test rejected both wrong-interface directions. Bad IDs, sizes, authentication and replay were rejected. The base catalog rejected illegal zone, floor and safety flags. |
| Security operations | The live fault, restored image, incident, denied, repeated and uncertain commands all reached their expected outcomes. The exported synthetic PPM matched the authorized frame and audit digest. The four- and six-guest synchronization tests reached the three authorized caches. |

The renderer checks and extended module runs are recorded separately.
See [the enforcement review](SECURITY.md#m7-review-of-the-final-guest).

### M5 and M6 integration on b4be6f2

Both aggregate targets passed on both accelerators. The base
simulator reboot retained a 594-record prefix in the six-guest case.
Both profiles exercised closure, sole survivor, zero stations,
temporary link outage, fresh login, GTK Core close and replay.
Stopping one group during ten-VM execution left the other group's
simulator active and its door fault durable.

| Extended workload | KVM | TCG |
|---|---:|---:|
| Four guests, publish to three caches | 94 ms | 96 ms |
| Six guests, publish to three caches | 24 ms | 40 ms |
| Six guests, injection through cache update | 941 ms | 441 ms |
| Mixed duration | 47.69 s | 52.06 s |
| Mixed QEMU CPU in cores | 0.75 | 1.01 |
| Mixed summed QEMU RSS, MiB | 2103 → 2104 | 2272 → 2001 |
| Four-guest profile reports / frames | 9780 / 3033 | 9551 / 2960 |
| Six-guest profile reports / frames | 10083 / 3128 | 9855 / 3056 |

All four issued profile runs observed zero dropped input. The 250 ms
simulator profile interval differs from the long exercise. Mixed replay
verified schedules, alerts, energy, inventory and the prior audit bytes.
The energy tests included stale readings, reset and reordered samples.
Control tests verified eleven audited commands, UTC events, manual
override, PA progress, duplicate, protected, failed, offline and timeout
cases. Service tests covered 30 contacts, the two-tenant stock race,
archive capacity, redaction and role-scoped report pages. GTK exercised
the 42% slider, two UTC edges, inventory alerts and all five dashboards.
The two schema paths covered refusal of downgrade on a previously
sealed six-VM copy, plus interrupted and resumed migrations.

On the active WSLg X display both KVM and TCG passed gtk_display.py.
It verified the mapped window by process ID and title, the secure
login marker and the guest framebuffer. Pointer injection, keyboard
and fullscreen testing used private Xvfb sessions only.

### Final renderer, GUI, resource and build results

The [machine-readable timing and stage record](evidence/m7/performance.json)
comes from scripts/m7_results.py. Both 22-stage drivers exited
successfully. KVM finished at 12:28:43 UTC and TCG at 12:31:07 UTC.
Two clean builds on each accelerator matched the working artifacts and
the other accelerator. The [scheduler](SCHEDULER.md) rerun matched
the published trials. Clang ASan and UBSan passed the shared projection,
depth, culling, near clip, invalid input and 721-position sweep. Boot
probes exercised Ring 3 rendering and the 2D path after exhausting
the scene allocation quota.

| Accelerator | View | Frames | Host seconds | FPS | ms/frame | Raster mean / peak guest ms |
|---|---|---:|---:|---:|---:|---:|
| KVM | Single | 244 | 7.918 | 30.82 | 32.4 | 6.97 / 16 |
| KVM | Dual 02 | 244 | 7.898 | 30.90 | 32.4 | 7.27 / 18 |
| KVM | Dual 03 | 246 | 7.942 | 30.97 | 32.3 | 7.09 / 18 |
| KVM | Performance dual 02 | 244 | 7.932 | 30.76 | 32.5 | 5.01 / 12 |
| KVM | Performance dual 03 | 245 | 7.925 | 30.91 | 32.3 | 4.79 / 12 |
| TCG | Single | 175 | 9.058 | 19.32 | 51.8 | 34.21 / 50 |
| TCG | Dual 02 | 160 | 9.105 | 17.57 | 56.9 | 37.11 / 52 |
| TCG | Dual 03 | 161 | 9.079 | 17.73 | 56.4 | 36.87 / 52 |
| TCG | Performance dual 02 | 203 | 9.367 | 21.67 | 46.1 | 26.29 / 36 |
| TCG | Performance dual 03 | 204 | 9.338 | 21.85 | 45.8 | 26.13 / 36 |

All runs used real, moving 3D views. The benchmark counted guest
redraws between serial markers. Actual display refresh depends on the
host. Both accelerators passed the saved preference reboot, dialog
capture, quiet alert, keyboard and scoped layer tests, 1080p scaled
picking and fullscreen toggle. The twelve input-to-visible title
samples gave 37.7 ms median on KVM (28.3–48.1) and 59.1 ms on TCG
(40.6–60.0), with zero dropped input. The M6 baselines were 38.8
and 59.2 ms. Small differences are within the observed variation.
Launch to secure measured 6.674 and 7.180 seconds respectively.

Each resource run kept the same shell process across six authenticated
sessions and eighteen map switches, camera subscriptions and picks.
The audit contained six sign-ins and sign-outs and eighteen views.
Exactly one allocation occurred. At all six sample points per run the
workstation had 7,262,208 user break bytes, zero descriptors and one
socket. Core had 23,609,344 bytes, two descriptors and four sockets.
Each kernel used 49,152 heap bytes. The workstation and Core free-page
pairs remained 57,775 and 53,617 on KVM, 57,771 and 53,613 on TCG.
All channel, message and mapping counts returned to zero.

### Final endurance and clean rebuild

The [two continuous runs](RELIABILITY.md) passed, including fresh Core
replay. Rechecked the four input hashes, ran make -j8 images and reran
make reproducible. The current kernel, initrd and two images matched
both independent builds. The local log is build/m7-post-soak.log.

## M7.1 connection recovery

The M7 control and instrumented traces are under build/m71. The first
corrected KVM WSLg run (recover) used all five issued roles on copies.
Core finished with 5 online, 5 sessions, 0 stale, 3724 reports, 1175
frames and 0 rejected. After an 8.8 s Core pause, all five marked data
stale and returned without a login. Station 2 measured a delayed response
of 4948 ticks followed by a fresh 4-tick probe before resynchronization.
No session was discarded. M7 lost all five under the same pause.

On a heavily loaded Windows disk a 3 s idle / 10 s absolute test had an
early expiry while waiting for its eight one-second queries. Core logged
a denied request journal write of 3468934 thousand cycles, just four
guest ticks. Standalone 4096-byte fdatasync times in WSL were 102–758 ms.
When the disk recovered the same check passed both on disposable tmpfs
and on ext4, with no changes to the test or session policy. The separate
carrier outage test passed on ext4. The tmpfs control also passed the
three registry phases, gateway restart and audit checks, scoped commands,
duplicate rejection and two export grants. These controls do not replace
the final disk regression or interactive exercise.
The original graphical login suite passed the delayed, offline editing,
fresh sign-in, missed logout, mouse and keyboard logout, expiry and
unknown workstation paths on KVM with disposable memory-backed media.

### Sustained WSLg load and the second storage correction

The first 30-minute attempt stopped at about 1,253 s including startup.
On disk-backed issued-profile copies, one door command triggered three
consecutive writes of 5,412,684, 2,803,705 and 2,853,238 thousand TSC
cycles. The corresponding PIT deltas were 2, 1 and 5 ticks. Facilities
and Tenant marked data stale and recovered. Core retained five sessions.
A click during the stale interval could not open Lighting. The test
failed. Retain build/m71/interactive30 for diagnosis only.

The revised guest sent completed replies earlier and combined the
matching observation and confirmation. KVM operations-test exercised
a positive result, separate rejection and timeout, then booted a new
Core and verified the saved prefix. Both export checks and gateway-test
also passed. In a subsequent short three-client expiry run under sustained
I/O pressure, check.elf exited 16 at the exchange type/correlation check.
The temporary filesystem control passed. After WSL reopened the unchanged
ext4 run passed idle expiry, absolute expiry, five reconnects and refusal
of the old token. See build/m7-paired-kvm.log, build/m71/pressure-session,
build/m7-paired-tmp-kvm.log and build/m7-paired-ext4-kvm.log.

On the same disk-backed build, the [guarded delay run](evidence/m71/guard71.jsonl)
opened a real confirmation for staff door 11 on WS-04, paused Core
for 8.8 seconds, then attempted to confirm during the delay. All five
stations went stale, displayed reconnecting, recovered and remained
authenticated. No new request for the door appeared. A fresh camera 10
event reached exactly the three subscribed observers checked by the
driver. Neither Facilities nor Tenant received that event during the
check. Shutdown and audit-prefix checks passed.

The stronger test failed on b0a0116 while trying to switch from staff
doors to CCTV during the pause. On the rebuilt image the same pointer
gesture succeeded before Core resumed. All five reconnected without
a login. The prior door confirmation remained canceled, the new event
reached the three authorized subscribers and the prefix check passed.
See [guard-nav-final](evidence/m71/guard-nav-final.jsonl) and the local
serial files under build/m71/guard-nav-final. The interrupted sustained71
exercise is excluded.

### TCG firmware memory

On a networked GTK guest at 128 MiB, the serial trace ended after
OVMF started the EFI application. The [actual boot screen](evidence/m71/tcg-boot-128.png)
showed a Limine high-memory allocation failure loading initrd.tar.
The monitor showed a halted CPU at RIP 0x5d1b091 with CR3 0x7801000.
An isolated no-NIC control reached userspace at that size. Holding
the network devices fixed, the 160 and 192 MiB probes both reached
MallShell. The live TCG workstation allocation is now 160 MiB. KVM
workstations keep 128 MiB. Both use one vCPU. The launcher argument
test passed and all five actual TCG workstations subsequently booted
and authenticated in WSLg. See build/m71/node*.txt for register dumps.

### M7.1 interactive desktop

The first TCG process was terminated by signal 15 before the second cycle.
No surviving QEMU guest or cgroup OOM kill was observed. Discard that
interval. The [new full TCG run](evidence/m71/interactive-tcg.jsonl)
passed the 1,800 s minimum after all five sign-ins on WSLg with
disk-backed issued-profile copies, 76 devices and normal policy.
The process exited zero including the prefix and process cleanup checks.
See M71_PERFORMANCE.md for timing and counts. Recheck the trace with

```sh
python3 scripts/interactive_report.py --accel tcg docs/evidence/m71/interactive-tcg.jsonl
```

The independent reader rejected a shortened duration, lost session,
extra login, stalled frames, duplicate result, dropped input, missing end
and mismatched accelerator in eight separate negative controls.

### M7.1 Windows controller

A first test encountered a WSL status read error while the group was
running. The precise cause was not established. The launcher now shows
the exit code and reads stdout diagnostics if stderr is empty. It
retries a failed automatic status read once. The driver also needed
an explicit Complete click after testing Standard. It correctly rejected
a four-member result in the six-member case. The final build passed
the missing-installation, missing-script and full Windows group tests
including the live log text. See WINDOWS.md for screenshots and limits.
The SHA-256 of the tested 64-bit PE is
`0a1873226a229ae91ce3714e3506a6d3f4470c670c69666ffdc4af08514b584e`.

The [sequential KVM check](evidence/m71/role-final.jsonl) also passed.
WS-06 exited independently, returned with the same node file and
required a fresh login. Both accelerators passed the mapped WSLg window
and framebuffer check. The updated KVM capture decoded 501 frames
including 185 distinct inputs. See build/m7-role-restart-kvm.log.

### M7.1 regression recovery

A parallel KVM registry run ended in check.elf exit 59 on WS-04.
The new administrator guest was still between the thread and MLFQ
boot checks. Both waiting clients reached their lease limits. The
standalone three-phase test and its full-suite repeat passed unchanged.
The original cause of the unusually slow boot is unknown. Diagnostic
serial and CPU files are under build/m71/slow-registry.

Both TCG and KVM reproduced check.elf exit 44 after a simulated
unresponsive light. The test client did not send heartbeats during
command waits. Core logged stale node 2 beside the uncertain device
126 result, so the next malformed schedule got the stale-connection
denial before reaching the schedule validator. See the saved
control-stale and kvm-control-stale logs under build/m71. The driver
now sends an authenticated keepalive on entry and every 750 ticks
while polling. It cannot renew idle time. The control timeout,
duplicate, malformed-input, denial and exact audit expectations are
unchanged. Both accelerators passed the targeted test with 11 audited
commands and reboot replay. Only the check guest changed. It shares
the initrd with the applications, so both full suites were rebuilt.

### M7.1 full regression at 206ddd9

All 22 required stages passed separately on KVM (07:16:19 UTC)
and TCG (07:07:16 UTC) on 29 December 2026. The independently
built trees agreed before the suites, after stress restoration and
after each pair of clean rebuilds. See the [stage and frame measurements](evidence/m71/performance.json)
and [KVM](evidence/m71/scheduler-kvm.json) and
[TCG](evidence/m71/scheduler-tcg.json) scheduler job data. The
1,280 × 720 Balanced motion results use the actual orbit markers
on private X servers. The titles use twelve input probes per mode.

| Measurement | KVM | TCG |
|---|---:|---:|
| Single orbit FPS | 31.88 | 30.07 |
| Two active orbits FPS | 31.72–31.78 | 29.99–30.07 |
| Performance orbits FPS | 31.63–31.87 | 30.22–30.31 |
| Input to visible title, median ms | 37.0 | 98.5 |
| Input range, ms | 22.8–41.8 | 76.2–127.8 |
| Repeated sessions / 3D cycles | 6 / 18 | 6 / 18 |

Both runs passed quota recovery, 1080p picking and display transitions,
and showed no drift in the lifecycle resource test. The TCG input
median was higher than the earlier M7 59.1 ms even with faster moving
orbits. The runs shared host capacity and do not isolate the cause.
Use Performance for slower machines and verify input responsiveness
locally. The lag and frame-rate measurements describe different paths.

### M7.1 endurance

Both tests began after the complete regression and the repeat Windows
group check. KVM ran 3,614.855 monotonic seconds and TCG 3,615.003.
Each process exited zero after independent audit replay. The separate
trace validator also passed. See [fresh counters and traces](RELIABILITY.md).

### KVM expiry boundary on the final images

The [higher-activity repeat](evidence/m71/kvm-busy-before-expiry.jsonl)
used `--stress --busy` with the same issued settings and a 15-second
period. The last successful sample at 1,798.302 seconds from launch
was about 1,786.25 s after all five logins. Core confirmed 236
commands over 118 cycles, with zero failed commands and zero journal
errors. All five users then saw expiration and Core showed five secure
connections with zero sessions. The final host-duration assertion
failed. This is a normal policy boundary, distinct from a transport
timeout. Preserve the issued expiry settings.

The first separate KVM lab run saw a 15.7 billion cycle gap in Core
output during an I/O pressure spike. Core retained all five sessions
and saw all five peers recover. The no-stale assertion failed and that
interval is excluded. A new run on freshly issued temporary identities
passed with zero stale transitions, authentication losses or input
drops over 1,800.049 host seconds. The reader requires the explicit
`--lab` option to accept its [one-hour-policy trace](evidence/m71/interactive-kvm-lab.jsonl).
The issued-profile duration result remains the TCG run.

### M7.1 local distribution

The candidate at c66c328 passed payload and ZIP integrity checks,
source comparison with the local Git revision, clean rebuild and
both prebuilt startup checks from a fresh Linux installation.
The bridge reported four and six guests respectively on KVM. Both
groups reached secure station readiness and stopped cleanly.
Separate negative archives with an unexpected member, a traversal
path, a missing image or a bad inner manifest were rejected.
The build host's two original profiles passed read-only diagnostics
and were stopped. No test QEMU remained.

## M7.2 desktop follow-up

A measurement attempt read the prefix of an in-flight serial line.
The final log contained a complete 249-frame record but the benchmark
had already aborted before the second workstation completed. The
reader now waits for the entire line, including the terminator and all
counters. scripts/interactive_test.py rejects truncated and malformed
lines. Both memory-backed comparisons were repeated with the same
corrected reader. The [additional five-role exercise](evidence/m72/trial-final.jsonl)
ran 65.003 seconds and completed a separate WS-06 restart and sign-in.
See [all paired results](M72_REPORT.md) including storage variation.
