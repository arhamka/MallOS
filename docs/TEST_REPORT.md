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
