# MallOS

MallOS is a bootable x86-64 teaching OS. **M7.1** runs the fictional
Tideway Arcade in QEMU. Core and MallShell are Ring 3 applications.
A separate Python simulator supplies 24 synthetic cameras, 28 ordinary
staff doors and eight groups of power, lighting and announcement devices
over a restricted second VirtIO network.
Only isolated simulation is supported.

## Windows and interactive deployment

See [Windows setup, controls and VS Code tasks](docs/WINDOWS.md) and
[the six-guest performance report](docs/M71_PERFORMANCE.md). The default
is Balanced. From WSL use `make mall-five PROFILE=balanced` with an issued
profile. The native Windows controller uses verified prebuilt images.
Build it with `bash scripts/windows.sh`. Keep the resulting MallOS.exe
and MallOS.ini together. No global WSL changes are required on the lab host.

[M7.1 handover and screenshots](docs/M7_REPORT.md) ·
[Build and release](docs/RELEASE.md) ·
[Live demo](docs/DEMO.md) ·
[Academic report](docs/ACADEMIC_REPORT.md) ·
[Viva](docs/VIVA.md)

![Tideway Arcade in the native interactive 3D viewer](docs/evidence/m7/twin/exploded.png)

The 2D plan and native 3D view share the same authorized locations.
In **Floor map**, select **3D digital twin**. Left-drag to orbit and
tilt, right-drag to pan and scroll to zoom. Use **Explode** and
**Orbit 360** to inspect all floors, then select **Ground** and click a
shop or camera. The arrow beside the layer name opens a scoped menu.
Escape closes the menu. Use **2D floor plan** to return at any time.

Both KVM and TCG passed the [22-stage verification](docs/TEST_REPORT.md#m71-full-regression-at-206ddd9),
[native scheduler comparison](docs/SCHEDULER.md) and
[continuous six-guest hour](docs/RELIABILITY.md). Run
`python3 scripts/release.py` after the build to assemble local images
and sources. Follow [the academic build](ENVIRONMENT.md#academic-outputs-and-packaging)
to recreate the editable DOCX and PPTX in build/academic. For the
complete Windows package follow [the ZIP checks](docs/RELEASE.md#checking-the-windows-zip-on-the-build-host).
The local EXE requires the adjacent ini, WSLg, Ubuntu, QEMU and OVMF.
The [actual launcher screen](docs/evidence/m71/complete.png) shows
a group running on a disposable installation.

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
2. [The launcher](scripts/qemu.py) starts a Q35 VM with 256 MiB RAM, a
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
