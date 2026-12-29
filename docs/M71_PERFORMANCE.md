# MallOS M7.1 interactive measurements

## Failure mechanism

The operator's original Core serial log went from five live sessions to
zero after a burst of device transitions. The interval from approximately
260.44 to 299.98 billion TSC cycles included a long gap in periodic Core
output. The next sample showed 15 records of lag and 1560 queued bytes.
Workstations went stale and cleared their sessions well before idle
expiry. Four had already recorded successful login locally. There was
no simultaneous Windows trace from that incident.

M7 compared the last reply to 3500 PIT ticks *before* servicing the TLS
stream. It could discard even a queued response. That took seven seconds
on a running station. Core allowed twelve seconds between heartbeats.
An 8.8-second QMP pause of Core reproduced the loss on all five
workstations in an otherwise healthy WSLg launch. M7.1 kept all five
connections, marked information stale, blocked operations, and required
a fresh correlated reply followed by data synchronization. A broken TLS
stream still requires sign-in. These experiments establish how the
logout happens. They cannot identify which host process initiated the
operator's original stall.

## Host and storage

The test machine exposed 20 logical CPUs on an Intel i7-13700H,
7749 MiB WSL RAM and 2048 MiB swap. KVM was checked with QMP in
every VM. On two disk-backed baseline attempts a type 4 VirtIO flush
exceeded 12 billion cycles. Other startups reached the 90 s LAN limit.
Standalone WSL fdatasync on a temporary 4 KiB file took 102–758 ms
during contention, then 2–14 ms during recovery. Windows reported
six requests queued on the physical disk. Memory pressure did not
rise comparably. An instrumented audit write took 1.72 billion cycles
but one PIT tick. MallFS masks IRQs in a write syscall. Guest ticks
alone therefore underestimate storage stalls.

M7 wrote one journal transaction per transition. On a warm boot 76
previously fresh devices can each go late and then fresh. Delayed
processing can itself cause more late transitions. Each transaction
has four flush barriers. Core now batches up to 16 disjoint changes,
keeps each record and its order, and waits for durability before
publication. A command commits before dispatch. A changed device observation and
the corresponding positive result may share a second durable write.
Refusals and uncertain results still commit separately.
The relay sends known unicast frames only to their assigned station.
The bounded output queue and single page request remain in force.
Core still serializes Argon2id at 19 MiB, two passes. A sustained
host disk stall can still disable persistent service. A failed flush
must never be reported as success.

## Controlled comparison

The first four columns used WSLg GTK, KVM, and memory-backed disposable
copies to isolate graphics and session behavior from storage pressure.
M7 was 58dba33 with the measurement probes from 37859ad. Each used
the same issued roles and device history, simultaneous submission,
ten idle seconds, two overlapping orbits, CCTV and an injected loss.
The last two columns are separate M7.1 disk-backed runs of six and
four guests. The former also repeated the pause. Only the deployment
script and test driver run on Ubuntu. Inputs target guest QMP sockets.

| Measurement | mem-old | mem-balanced | mem-quality | mem-performance | disk-balanced | standard |
|---|---:|---:|---:|---:|---:|---:|
| VM count | 6 | 6 | 6 | 6 | 6 | 4 |
| Startup s | 14.679 | 11.852 | 12.962 | 11.822 | 12.501 | 13.82 |
| Login median s | 2.065 | 2.399 | 2.064 | 1.256 | 2.341 | 1.376 |
| Last login s | 2.676 | 2.707 | 2.646 | 1.53 | 2.555 | 1.559 |
| idle Core CPU % | 19.3 | 16.2 | 16.7 | 16.8 | 16.5 | 13.3 |
| idle mean WS CPU % | 15.4 | 12.22 | 12.1 | 12.8 | 11.6 | 10.133 |
| idle host CPU % | 6.47 | 5.47 | 5.21 | 4.96 | 4.85 | 2.93 |
| idle host used MiB | 3067 | 2267 | 2249 | 2254 | 2250 | 1886 |
| idle QEMU summed RSS MiB | 2079 | 1378 | 1379 | 1383 | 1380 | 945 |
| idle swap MiB | 395 | 395 | 395 | 395 | 395 | 395 |
| idle I/O wait µs | 232 | 1013 | 47459 | 468 | 432 | 807 |
| idle Core free MiB | 209.434 | 145.41 | 145.41 | 145.41 | 145.41 | 145.41 |
| idle WS2 free MiB | 229.094 | 101.074 | 101.074 | 101.074 | 101.074 | 101.074 |
| idle Core user MiB | 22.516 | 22.516 | 22.516 | 22.516 | 22.516 | 22.516 |
| idle WS2 user MiB | 3.516 | 3.516 | 3.516 | 3.516 | 3.516 | 3.516 |
| idle all heaps KiB | 288.0 | 288.0 | 288.0 | 288.0 | 288.0 | 192.0 |
| idle dropped input | 0 | 0 | 0 | 0 | 0 | 0 |
| idle devices | 76 | 76 | 76 | 76 | 76 | 76 |
| active Core CPU % | 30.58 | 30.41 | 30.38 | 28.32 | 33.73 | 23.92 |
| active mean WS CPU % | 46.814 | 42.552 | 41.708 | 30.934 | 43.798 | 47.29 |
| active host CPU % | 17.02 | 15.17 | 14.83 | 11.88 | 16.49 | 10.99 |
| active host used MiB | 3071 | 2275 | 2244 | 2254 | 2257 | 1874 |
| active QEMU summed RSS MiB | 2081 | 1379 | 1381 | 1384 | 1382 | 945 |
| active swap MiB | 395 | 395 | 395 | 395 | 395 | 395 |
| active I/O wait µs | 6562 | 1742 | 35491 | 128382 | 3040 | 2098 |
| active Core free MiB | 209.434 | 145.41 | 145.41 | 145.41 | 145.41 | 145.41 |
| active WS2 free MiB | 225.676 | 97.656 | 97.656 | 97.656 | 97.656 | 97.656 |
| active Core user MiB | 22.516 | 22.516 | 22.516 | 22.516 | 22.516 | 22.516 |
| active WS2 user MiB | 6.926 | 6.926 | 6.926 | 6.926 | 6.926 | 6.926 |
| active all heaps KiB | 288.0 | 288.0 | 288.0 | 288.0 | 288.0 | 192.0 |
| active dropped input | 0 | 0 | 0 | 0 | 0 | 0 |
| active devices | 76 | 76 | 76 | 76 | 76 | 76 |
| Argon2 median guest ms | 32 | 42 | 34 | 36 | 28 | 32 |
| Core queue peak bytes | 280 | 560 | 560 | 280 | 560 | 560 |
| Event lag peak records | 0 | 0 | 0 | 0 | 0 | 0 |
| Journal peak logged Mcycles | 39.375 | 40.379 | 45.491 | 33.544 | 92.322 | 65.745 |
| Input queue peak | 1 | 1 | 1 | 1 | 1 | 1 |
| Heartbeat median interval guest ms | 2002 | 2003.0 | 2002.0 | 2002 | 2002.0 | 2002.0 |
| Heartbeat median RTT guest ms | 12 | 12.0 | 12.0 | 12 | 11.0 | 8.0 |
| Heartbeat max RTT guest ms | 78 | 30 | 28 | 32 | 64 | 26 |
| Unexpected drops before pause | 0 | 0 | 0 | 0 | 0 | 0 |
| Camera loss to authorized event s | 0.834 | 0.371 | 0.688 | 0.193 | 0.473 | 1.014 |
| Two views mean FPS per guest second | 28.957 | 30.587 | 30.672 | 31.114 | 30.662 | 30.985 |
| Two views mean FPS per host second | 28.319 | 29.883 | 29.998 | 30.401 | 29.936 | 30.292 |
| draw guest ms per paint | 14.634 | 13.003 | 12.585 | 2.324 | 14.594 | 10.507 |
| copy guest ms per paint | 9.522 | 6.116 | 6.44 | 5.412 | 6.495 | 5.56 |
| Mean paint guest ms | 24.156 | 19.118 | 19.025 | 7.735 | 21.09 | 16.068 |
| Peak paint guest ms | 52 | 50 | 44 | 24 | 44 | 52 |
| Drops in 8.8 s pause | 5 | 0 | — | — | 0 | — |

CPU percentages per VM refer to one logical CPU. Host CPU covers WSL
across all CPUs. RSS sums can double count shared pages. Host used
memory subtracts MemAvailable. The pressure counter is Linux PSI
some. Guest free memory uses 4096-byte physical pages. User memory is
break allocation. The paint means use the completed three-second
counter windows reported within each orbit and can include the start
transition. Host FPS times the input through the serial end marker.
Camera delivery includes the simulator's report cadence and is just
one event per run. Blank entries indicate an unperformed pause.
Use the numeric [traces](evidence/m71) for per-VM CPU, network, memory,
queue, socket and device counters. Regenerate the table with
scripts/perf_report.py against the original run folders.

On unmodified M7 with disk-backed copies, readiness was 14.985 s,
last login 2.928 s, idle WSL CPU 5.76%, active WSL CPU 19.63% and
the camera event arrived in 0.910 s. All five stations went offline
during the intentional pause. The headless and private-X controls
showed 2.77% and 3.01% idle WSL CPU. The headless comparison ends at
the dashboard. Xvfb handled two moving views with 10.55% active WSL
CPU, appreciably below the WSLg run. Different disk conditions
preclude attributing that whole difference to the compositor.

Balanced reaches approximately 30 FPS on the measured host and keeps
native detail unless raster work exceeds budget. Performance gives
lower moving-view CPU demand for slower hosts. Quality keeps full
motion resolution. One vCPU per guest matches the kernel. Core uses
192 MiB and each KVM workstation uses 128 MiB. Networked TCG workstations use 160 MiB for firmware headroom. Budget for QEMU, WSLg and
the host in addition to guest RAM. The 4-VM and 6-VM results above
describe this machine. Minimum hardware has not been established. The first paired Balanced
median sign-in was slower than the M7 median. A single run per mode
does not establish a general change in authentication speed.

## Thirty-minute desktop acceptance

The [TCG trace](evidence/m71/interactive-tcg.jsonl) covers **1,800.064
monotonic seconds after all five logins** on WSLg, Balanced, one Core
and five workstations. The issued accounts, identities, audit prefix
and normal expiry policy came from a stopped deployment copy on ext4.
Each of 32 cycles opened two moving views, exercised an ordinary door
and a light, entered a private stock change, opened reports and injected
a camera failure and restore. The driver required a matching version
on the three authorized observers and rejected cross-role disclosures.
All 64 commands completed. Core appended 467 records and received 136,028
new reports including 42,903 synthetic frames. Median time from signal
loss to three synchronized states was 0.765 s. The maximum was 1.097 s.
Summed QEMU RSS ranged from 1,704 to 1,709 MiB. WSL used 2,920–2,970
MiB. No session dropped, reauthenticated, went stale or expired. No
input drop was logged. The prefix and group cleanup checks passed.

On KVM with the same issued policy, 32 cycles and 64 commands also
completed with no transport failure. All five accounts hit absolute
expiry near the end, before the final host-clock assertion. The
[partial trace](evidence/m71/kvm-before-expiry.jsonl) documents that
result separately. The guest PIT and WSL monotonic clock can disagree.
Never promise uninterrupted use beyond the configured session limit.
The hour-long tests use their own purpose-issued test accounts.

A [busier KVM repeat](evidence/m71/kvm-busy-before-expiry.jsonl) used
the same issued policy and a 15-second period. All 236 commands in 118
cycles completed, followed by absolute expiry before the host deadline.
It also fails the strict half-hour gate.

To isolate the lease boundary, the [KVM control](evidence/m71/interactive-kvm-lab.jsonl)
used fresh identities and volumes, the five role credentials from a
locked copy, the normal 300-second idle limit and a 3,600-second
absolute lifetime set before first boot. All five users stayed signed
in for 1,800.049 host seconds on WSLg with 32 cycles, 64 confirmations,
136,104 new reports and 42,927 new frames. Median three-observer delivery
was 0.542 s with a 1.031 s maximum. Summed QEMU RSS was 1,378–1,380
MiB. The original deployments retain their normal limits. The control
demonstrates transport stability separately from the default-policy run.
