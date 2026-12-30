<div align="center">

# MallOS
**A bootable x86-64 operating system for a simulated shopping mall**

[Quick start](docs/QUICK_START.md) · [Complete user manual](docs/USER_MANUAL.md) · [Stage 2 verification](docs/FINAL_STAGE_2_REPORT.md)

[Explore the screens](docs/M72_REPORT.md) · [Build](#boot-a-fresh-installation) · [Windows](docs/WINDOWS.md) · [Demo](docs/DEMO.md) · [Evidence](docs/TEST_REPORT.md)

[Stage 1 completion report](docs/FINAL_STAGE_1_REPORT.md) · [Documentation inventory](docs/FINAL_DOCUMENTATION_INVENTORY.md) · [Release checklist](docs/FINAL_RELEASE_CHECKLIST.md)

![Four floors separated in the guest software renderer](docs/evidence/m72/twin/exploded.png)

</div>

A camera in Tideway Arcade stops reporting. Security can find it on the
floor plan, pick the marker in the 3D building and acknowledge the case.
A manager sees the change on a different computer. A tenant sees only
the inventory and events allowed for their unit.

MallOS uses this fictional site to study how a kernel schedules work,
protects private data and keeps several operators in sync. It boots
under UEFI, installs its own interrupt handlers and page tables, starts
Ring 3 programs and draws into a guest framebuffer. Each Core Server
and workstation is a separate virtual machine. Windows launches the
group. A Python simulator supplies the 76 fictional devices.

**Educational simulation only.** Keep both networks isolated. Never
connect real cameras, doors, public address or life-safety equipment.

| Graphite · workstation | Graphite · deployment |
|---|---|
| ![Administrator overview](docs/evidence/m72/m6-dashboard-admin.png) | ![Windows controller running a six-guest group](docs/evidence/m72/complete.png) |

## Boot a fresh installation

Use Ubuntu 24.04 or Ubuntu in WSL2 with WSLg. Start in an unused
directory on a Linux filesystem. See [dependencies](ENVIRONMENT.md)
for private display testing and [the Windows guide](docs/WINDOWS.md)
for prebuilt images. KVM is selected when usable. TCG is the software
fallback.

```sh
sudo apt-get install make clang lld llvm nasm mtools python3 python3-cryptography libargon2-1 ovmf qemu-system-x86 qemu-system-gui
make -j8 images
make test
python3 scripts/launcher.py manifest
```

For a **new profile only**, run the matching provisioning command once.
Keep the generated account handout and all writable data private.
Back up existing stopped groups before an upgrade.

| Deployment | New profile | Launch | Stop from a second terminal |
|---|---|---|---|
| Core and three workstations | `make provision` | `make mall` | `make stop` |
| Core and five workstations | `make provision-five` | `make mall-five PROFILE=balanced` | `make stop-five` |

- **Windows** — Keep `MallOS.exe` and `MallOS.ini` together in a local
  folder. The template selects Ubuntu-24.04 and `~/Projects/MallOS-M72`.
  Double-click the unsigned launcher, choose Complete and Balanced,
  check Diagnostics and click **Launch MallOS**.
- **VS Code** — Open the project in WSL. Choose **Tasks → Run Task →
  MallOS · Launch complete** or a MallOS configuration in Run and Debug.
- **Inside the guest** — Open **Floor map → 3D digital twin**. Drag
  to orbit, right-drag to pan and scroll to zoom. Try **Explode**,
  isolate Ground, then pick a shop or camera. Use **2D floor plan**
  to switch back. The gear opens **Settings**. Select Graphite or
  Midnight and save the preference on that workstation.

## How the system fits together

```text
 MallShell × 3 or 5        Core Server               Field simulator
 MallUI · 2D · 3D          Accounts · grants         24 CCTV · 28 doors
           <── mutual TLS ──>  MallProto             8 meters · 8 lights
                           Audit · gateway <──────>  8 PA zones
                             MallFS + MallDB         isolated network
```

Core checks permissions and unit scope on requests and on outgoing
events. The five roles are Administrator, Mall Manager, Security
Operator, Facilities Operator and Tenant. Workstations share a catalog
of 30 shops across four floors. The native software renderer writes
colour, depth and object ID together. A pick finds the visible object.
A separate confirmation is required for a device command. Delayed
data disables operations until authenticated synchronization succeeds.

| Directory | Implementation and reading |
|---|---|
| [boot](boot) · [kernel](kernel) | Limine, C11, NASM, x86-64 exceptions, VirtIO, scheduling and [syscalls](docs/SYSCALLS.md) |
| [user](user) | Core, MallShell, [MallUI](docs/MALLUI.md), [rasterization](docs/RENDERER.md), [MallDB](docs/DATABASE.md) and reports |
| [scripts](scripts) · [tests](tests) | Python provisioning, simulator, QEMU automation, negative cases and host probes |
| [windows](windows) · [.vscode](.vscode) | C# Windows Forms controller and editor tasks |
| [assets](assets) · [vendor](vendor) | Raster fonts and pinned third-party inputs with their notices |
| [docs](docs) | [Architecture](docs/ARCHITECTURE.md), [network](docs/NETWORK.md), [MallProto](docs/MALLPROTO.md), [security](docs/SECURITY.md) and [project log](docs/PROJECT_LOG.md) |

The [thirteen OS concepts](docs/OS_CONCEPTS.md) cover boot, kernel
architecture, processes, threads, scheduling, memory, interrupts,
devices and I/O, filesystems, networking, interprocess communication,
synchronization and protection. Each entry identifies code and a test.

## Evaluation and limits

See the [M7.2 comparison and gallery](docs/M72_REPORT.md), [scheduler
experiments](docs/SCHEDULER.md), [continuous exercises](docs/RELIABILITY.md)
and [regression record](docs/TEST_REPORT.md). Both accelerators
passed 23 stages and separate uninterrupted hours. Each confirmed
26 commands and replayed the audit prefix. In the paired WSLg test
with two moving scenes, M7.1 and M7.2 averaged 30.571 and 30.501 FPS per
view on KVM with memory-backed copies. The disk-backed comparisons
include a slower start during high I/O pressure.
Timing depends on the host and storage load. Each guest uses one virtual
CPU. Operator sessions still expire under Core policy. A disk stall can
temporarily interrupt service. Read the [known issues](docs/KNOWN_ISSUES.md).

[Release and verification](docs/RELEASE.md) · [Academic report](docs/ACADEMIC_REPORT.md) · [Viva](docs/VIVA.md) · [Publication review](docs/PUBLICATION.md)

[Private prerelease](https://github.com/arhamka/MallOS/releases/tag/v0.7.2-rc.1) · [Source and build checks](docs/RELEASE.md)

This is a release candidate on `feature/final-release`. The owner
retains the rights to the original code. Third-party licenses are
listed in the [publication review](docs/PUBLICATION.md).

<details>
<summary>Operational walkthroughs and earlier milestone commands</summary>

### Earlier milestones

[Command Center](docs/evidence/m5/overview.png) ·
[Floor plan](docs/evidence/m5/floor-1.png) ·
[Four camera feeds](docs/evidence/m5/grid.png) ·
[Door](docs/evidence/m5/locked.png) ·
[Incident](docs/evidence/m5/incident.png)

[M6 demonstration and acceptance report](docs/M6_REPORT.md) ·
[Dashboard](docs/evidence/m6/m6-dashboard-admin.png) ·
[Energy](docs/evidence/m6/m6-history.png) ·
[Lighting](docs/evidence/m6/m6-schedule.png) ·
[Announcements](docs/evidence/m6/m6-announcement.png) ·
[Stock](docs/evidence/m6/m6-low-stock.png) ·
[Reports](docs/evidence/m6/m6-operations.png)

## Start M7

Install the [build and test dependencies](ENVIRONMENT.md) and run
`make -j8`. Reuse issued profiles. On a new checkout only, run
`make provision` or `make provision-five` once for a new group.
**Back up each stopped profile before first use.** Follow the
[upgrade procedure](docs/DATABASE.md#m6-backup-and-migration-procedure).
The first mall launch seals schema 2 and appends directory and example
stock records to the existing audit chain. Older binaries cannot read
the upgraded database.

| Group | Start in a graphical terminal | Stop from a second terminal |
|---|---|---|
| Core + three stations | `make mall` | `make stop` |
| Core + five stations | `make mall-five` | `make stop-five` |

Closing a workstation window leaves Core, the other stations and the
simulator running. To reopen WS-02, run `make restart-workstation WS=2`
in another terminal. For WS-06 in the larger deployment, run
`make restart-workstation-five WS=6`. Sign in again. Closing **Core**
stops its entire group. See [workstation lifecycle](docs/NETWORK.md#independent-workstations).

Use the existing private handout for the selected group. Sign in as
Security on one workstation and Manager on another. The overview shows
authorized live totals. Select **Floor map** to inspect the B1, ground,
first and second levels. Select a zone for its linked locations. Select
a marker for details. Zoom doubles plan dimensions and the four pan
buttons move the viewport. Fit restores the original coordinates.
Click a filter to cycle its available values. Use Tab and Shift+Tab to
move focus, Enter to activate, and Escape to close a modal or sign out.

### Demonstrate a fault and a command

1. Open CCTV on Security. Switch between the list, enlarged view
   and four-camera grid. Run `make camera-loss` for camera #10.
   Inspect the unavailable image, map marker, incident and both timelines.
   Run `make camera-restore` to clear the signal fault.
2. Open Doors. Select staff door #11, choose Lock and confirm.
   The display waits for the simulator result. Check the request and
   confirmed state on Manager. Unlock it using the same confirmation.
3. Run `make door-forced`. In Incidents, select staff door #11,
   acknowledge the fault and open its location. Run `make door-normal`
   before resolving. Acknowledgement alone never clears an active fault.
4. Run `make device-offline` and observe the delayed then offline
   controller. Run `make device-online` to resume reports.
5. In Shops, search for Yuzu or a unit number. Open the matching floor.
   The Tenant overview links the signed-in account to its own shop.
   An administrator can suspend and resume a healthy device from its
   map details, with confirmation. Only simulated anchors are supported.

For six VMs add `MALL_DIR=private-five` to each simulator control.
See [all controls](docs/NETWORK.md#running-tideway-arcade),
[role boundaries](docs/SECURITY.md#m5-authorization),
[protocol](docs/MALLPROTO.md#m5-operations) and
[test evidence](docs/TEST_REPORT.md). The original `make network` and
`make network-five` commands retain the M4 workflow without simulators.

### Exercise the extended modules

1. On Facilities, open Energy and let several ten-second samples arrive.
   Select a floor and zone. Use `make energy-peak`, wait for the alert
   and use `make energy-normal`. Acknowledge and close the recovered
   incident from an authorized management station.
2. Select Lighting, review a level and confirm it. Check the result
   from Manager. Set an enabled UTC schedule. Manual overrides hold
   until resumed or the rule is edited.
3. In PA zones, use Security, Manager or Administrator to preview and
   confirm a fictional template. Watch the simulated progress and end
   state. There is no audio output.
4. On Tenant, open Inventory, edit a product, remove enough stock to
   reach its threshold and then replenish it. Check Movements and the
   private reports. Changes on a demonstration disk persist.
5. Open Reports on Manager and filter recent operations. Open
   Administration on Administrator to inspect stations and audit rows.

See [facility controls](docs/NETWORK.md#m6-simulator-controls) for
endpoint failures and recovery. See [verification](ENVIRONMENT.md#m6-verification)
for disposable tests that include both deployment sizes.

## M4 reference

[View the captured administrator workspace](docs/evidence/m4/activity.png)
or [browse all role, outage and recovery screenshots](docs/TEST_REPORT.md#graphical-login-demonstration).

## Networked login

Install the [build and test dependencies](ENVIRONMENT.md). From the
repository root run `make -j8`, then `make provision` once, followed by
`make network` in a graphical session. This lightweight profile starts one server and three workstations.
Use the synthetic account names
and passwords in private/accounts.txt. Tab changes fields,
Enter signs in, and Escape clears the form or logs out. Stop the group
with `make stop`. Run `make headless` for a persistent windowless LAN.
See the [network guide](docs/NETWORK.md) for single-guest commands,
provisioning, media, isolation and recovery.

See [architecture](docs/ARCHITECTURE.md), [syscall ABI](docs/SYSCALLS.md),
[test report](docs/TEST_REPORT.md), [limitations](docs/KNOWN_ISSUES.md)
and [next steps](docs/NEXT_STEPS.md).

## Build and run

Use the [audited WSL2 environment](ENVIRONMENT.md) from the repository root.
The build uses Make, llvm-ar, llvm-objcopy, Clang targeting `x86_64-elf`, LLD, NASM, Python 3
and mtools. It runs offline and checks the [pinned Limine files](vendor/limine/README.md)
against their SHA-256 manifest.

| Command | Result |
| --- | --- |
| `make` | Build `build/mallos.elf`, `build/server.img` and `build/workstation.img` |
| `make run-server` | Boot the Core Server image in a QEMU window with serial output in the terminal |
| `make run-workstation` | Boot the Workstation image the same way |
| `make test` | Test both roles, invalid role, input, storage, graphics and isolation |
| `make stress ACCEL=tcg` | Extend each scheduler workload to 12,000 ticks with a 90-second VM deadline |
| `make recovery` | Reboot a disposable MallFS disk, cut power after a flushed commit, replay and reject corruption |
| `make negative` | Boot a damaged archive and inject a block read failure |
| `make verify` | Verify Limine, lwIP, BearSSL and Monocypher manifests |
| `make clean` | Remove all generated files in `build/` |

Interactive boots require a graphical session. Close the QEMU window to
stop a VM. The launcher selects KVM with `-cpu host` when `/dev/kvm` is
usable for a KVM API probe and test VM creation, otherwise TCG. Use `make test ACCEL=tcg` to force
software emulation or `make test ACCEL=kvm` to require KVM.

## Five simultaneous roles

Run `make provision-five` once and `make network-five` to open **six
VMs**. Use the separate handout in `private-five/accounts.txt` for
admin, manager, security, facilities and tenant. Stop this profile with
`make stop-five`. The default four-VM profile and its disks stay in
`private/`. A three-station registry cannot supply five identities by
changing the launch count alone. [Launch options](docs/NETWORK.md)

## Local demonstration accounts

Both launch profiles can use the same five demonstration passwords.
The private input file `.demo-accounts` and the two generated handouts
stay outside Git. A fresh checkout without that input generates random
passwords. To apply local credentials to two existing, stopped profiles,
run `make update-accounts`. This preserves certificates and appends
changes to initialized server history. See [account setup and recovery](docs/NETWORK.md#development-passwords).

## Pointer controls

Graphical workstations use QEMU GTK absolute input by default. Move
inside the guest to point, click to place the caret, or drag to select
text. The arrow tip is the click position, including at the screen
edges. Ctrl+Alt+F toggles fullscreen. For a relative mouse, launch
with `make network POINTER=ps2` or `make network-five POINTER=ps2`.
Click once to capture the pointer and use Ctrl+Alt+G to release it.

## Standalone boot path

1. [The image builder](scripts/image.py) creates a raw disk containing
   a 64 MiB FAT32 EFI System Partition (MBR type 0xEF, LBA 2048). No
   mounts or privileged disk access are needed.
2. [The launcher](scripts/qemu.py) starts a Q35 VM with 192 MiB for
   Core or 128 MiB (KVM) / 160 MiB (TCG) for a workstation, a
   read-only VirtIO boot disk, separate 4 MiB data disk and no network. OVMF uses read-only
   `/usr/share/OVMF/OVMF_CODE_4M.fd` and a private writable copy of
   `OVMF_VARS_4M.fd` for each VM.
3. UEFI starts `/EFI/BOOT/BOOTX64.EFI`. Limine reads
   [limine.conf](boot/limine.conf) and loads `/boot/mallos.elf`. Both
   images offer both entries, with a one-second timeout and different
   defaults. Each entry passes exactly `role=server` or `role=workstation`.
   Missing and unknown values trigger a panic. Only the dedicated test image uses role=probe.
4. [The linker script](kernel/arch/x86_64/linker.ld) places the kernel at
   `0xffffffff80000000` and retains Limine's writable requests. The
   [assembly entry](kernel/arch/x86_64/entry.asm) aligns the bootloader
   stack for the System V ABI and calls [kernel_main](kernel/boot.c).
5. The kernel uses Limine protocol base revision 3 and header API revision 2.
   It checks the framebuffer, firmware, loader, role, memory map, higher-half
   direct map and ACPI RSDP. The memory total includes only ranges marked
   usable. The kernel uses the RSDP to locate the ACPI MADT.
   Limine supplies a required USTAR initrd containing the applications, station configuration, font atlas and license.
6. COM1 runs at 115200 8N1. Log timestamps are elapsed TSC ticks from
   serial initialization. The display driver draws into a 32-bit RGB
   framebuffer using its pitch and channel shifts. A panic reports its
   reason on serial and on screen if the display has been initialized.

## Media and test evidence

The standalone launcher creates disks/server.raw and disks/workstation.raw
on first use. They survive make clean. The probe and automated recovery
tests use temporary files. Only attach dedicated virtual images. The OS
is for simulation and has no control path to life-safety equipment.

The tests check ordered serial markers, fault codes, resource counts,
preemption and framebuffer pixels. QEMU monitor injection drives real
PS/2 devices. The standard deadline is 30 seconds per VM. Inspect
build/login.png, build/masked.png, build/unavailable.png and the matching
role .log, .monitor.log and .cpu.log files. Subsequent tests replace them.
Recovery overwrites server.log with the intentional rejection case.
The [CI workflow](.github/workflows/boot.yml) targets TCG.

See the [project log](docs/PROJECT_LOG.md) and [test report](docs/TEST_REPORT.md).

## M4 commands

Run `make storage ACCEL=tcg` for disposable MallFS v2 migration, capacity
and recovery tests. Create a separate volume with
`python3 scripts/mallfs.py disks/server-v2.raw` after creating the disks
directory. To copy a clean offline v1 disk instead, use
`python3 scripts/mallfs.py disks/server-v2.raw --import-v1 disks/server.raw`.
The destination must be new. The importer rejects a pending journal.
Recover a separate copy through the v1 guest before importing in that
case. Preserve the original and check the imported records before use.

Run `make ethernet ACCEL=tcg` (or `ACCEL=kvm`) to boot two dedicated
test guests on a private Ethernet segment. Inspect build/<accelerator>/nettest-{1,2}.log.

Use `make transport ACCEL=tcg` for the isolated lwIP echo and loss test.

`make sockets ACCEL=tcg` runs the protected Ring 3 TCP suite. See
[the socket ABI](docs/SYSCALLS.md) for calls 33–42.

`make cluster ACCEL=tcg` launches a test server and three workstation
VMs, waits for concurrent Ring 3 streams and verifies independent
persistent writes before exit. Serial and reset logs are under build/<accelerator>/lantest-*.
The command owns and stops all QEMU children on completion or Ctrl+C.
Use only disposable media. The cluster test carries synthetic probe
bytes and does not submit credentials.

Use `make crypto` for in-guest library vectors, entropy, wiping and UTC.

Run `make tls ACCEL=tcg` for disposable mutual TLS checks or
`make provision` to create a fresh private development CA and distinct
node credentials. Read [the security and provisioning notes](docs/SECURITY.md)
before use. Never commit or share the private directory.

`make protocol` runs the [MallProto](docs/MALLPROTO.md) codec tests
under host sanitizers and in two isolated TLS guests.

`make core` boots the networked server image and three independent
guest clients to test authenticated workstation identity and liveness.
Run `make database` for [MallDB](docs/DATABASE.md) reboot and fault tests.

Use `make auth ACCEL=tcg` for centralized login, disabled-account,
lockout, token and logout checks in disposable VMs. Development
provisioning writes a private operator handout under private/accounts.txt.
Keep it on the host and never use real passwords.
Use `make roles` for the five-role server-side permission suite.
Use `make registry` for three-boot revocation, account and re-enrollment tests.
Use `make sessions` for idle expiry and repeated TLS session isolation checks.
Use `make presence` to interrupt a workstation link and verify recovery.

Use `make events` for event replay and rollover, `make audit` for
authorization and full-volume handling, and `make gui` for framebuffer
verification. `make networking`, `make security` and `make persistence`
run grouped checks. `make regression ACCEL=tcg` runs the complete
headless suite including launcher lifecycle and five-workstation GUI.
With the [additional X11 packages](ENVIRONMENT.md), run
`make pointer-test ACCEL=tcg` and
`ACCEL=tcg python3 scripts/launchtest.py --gtk` for actual GTK input.
Repeat with ACCEL=kvm on a KVM host. `make reproducible` compares
the local build with two independent clean builds. Run the longer
scheduler stress separately. For the full M7 driver and continuous exercise
see [M7 verification](ENVIRONMENT.md#m7-verification).

</details>
