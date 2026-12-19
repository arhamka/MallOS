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
