# MallOS

MallOS is a freestanding x86-64 operating system for the simulated mall
described in the [project specification](docs/PROJECT_SPEC.md). **M1
(first boot)** runs the same higher-half kernel in Core Server and
Workstation modes. Each displays its role, usable memory and video mode,
logs the boot handoff over COM1, then halts with interrupts disabled.
There is no login prompt or user space yet.

## Build and run

Use the [audited WSL2 environment](ENVIRONMENT.md) from the repository root.
The build uses Make, Clang targeting `x86_64-elf`, LLD, NASM, Python 3
and mtools. It runs offline and checks the [pinned Limine files](vendor/limine/README.md)
against their SHA-256 manifest.

| Command | Result |
| --- | --- |
| `make` | Build `build/mallos.elf`, `build/server.img` and `build/workstation.img` |
| `make run-server` | Boot the Core Server image in a QEMU window with serial output in the terminal |
| `make run-workstation` | Boot the Workstation image the same way |
| `make test` | Run bounded headless tests for both roles and a deliberately invalid boot role |
| `make verify` | Check the vendored loader, header and licence |
| `make clean` | Remove all generated files in `build/` |

Interactive boots require a graphical session. Close the QEMU window to
stop a VM. The launcher selects KVM with `-cpu host` when `/dev/kvm` is
readable and writable, otherwise TCG. Use `make test ACCEL=tcg` to force
software emulation or `make test ACCEL=kvm` to require KVM.

## Boot path

1. [The image builder](scripts/image.py) creates a raw disk containing
   a 64 MiB FAT32 EFI System Partition (MBR type 0xEF, LBA 2048). No
   mounts or privileged disk access are needed.
2. [The launcher](scripts/qemu.py) starts a Q35 VM with 256 MiB RAM, a
   read-only virtio disk and no network. OVMF uses read-only
   `/usr/share/OVMF/OVMF_CODE_4M.fd` and a private writable copy of
   `OVMF_VARS_4M.fd` for each VM.
3. UEFI starts `/EFI/BOOT/BOOTX64.EFI`. Limine reads
   [limine.conf](boot/limine.conf) and loads `/boot/mallos.elf`. Both
   images offer both entries, with a one-second timeout and different
   defaults. Each entry passes exactly `role=server` or `role=workstation`.
   Missing and unknown values trigger a panic.
4. [The linker script](kernel/arch/x86_64/linker.ld) places the kernel at
   `0xffffffff80000000` and retains Limine's writable requests. The
   [assembly entry](kernel/arch/x86_64/entry.asm) aligns the bootloader
   stack for the System V ABI and calls [kernel_main](kernel/boot.c).
5. The kernel uses Limine protocol base revision 3 and header API revision 2.
   It checks the framebuffer, firmware, loader, role, memory map, higher-half
   direct map and ACPI RSDP. The memory total includes only ranges marked
   usable. The RSDP physical address is logged for later ACPI work.
   Boot modules are optional and M1 supplies none.
6. COM1 runs at 115200 8N1. Log timestamps are elapsed TSC ticks from
   serial initialization. The display driver draws into a 32-bit RGB
   framebuffer using its pitch and channel shifts. A panic reports its
   reason on serial and on screen if the display has been initialized.

## Test evidence

`make test` checks ordered serial markers and samples glyphs in QEMU
screen captures at 1280 × 720. The invalid image must reach the panic
path. Each VM has a 30-second deadline and is stopped on completion or
error. Inspect `build/{server,workstation,invalid}.log` and the matching
`.png` files. The [CI workflow](.github/workflows/boot.yml) runs these
checks with TCG on pushes and pull requests.

See the [project log](docs/PROJECT_LOG.md) for measured results and
remaining milestones.
