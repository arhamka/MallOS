# Graphite documentation inventory

Use this index for the user manual and the subsequent learning and viva guide. It describes the private prerelease **v0.7.2-rc.1**, source `26bc536084f1818892e12bdc14fcf5f799a61b1a`. The local Stage 1 revision also coordinates the three clients in `scripts/coretest.py` before the relay starts. The last guest change is `a75998f` and the controller is from `a3dcb25`. The [Stage 1 report](FINAL_STAGE_1_REPORT.md) distinguishes new runs, earlier evidence and manual gates. v1.0.0 remains a target.

## Install and build

Use Ubuntu 24.04 x86-64 on a Linux filesystem. Start at the source root. Use WSL 2 with WSLg for the Windows route. Keep the repository, test profiles and logs under the Linux home directory. Only the controller and its ini need a local Windows folder. A graphical Linux session works for GTK launches independently of Windows. The Windows bridge specifically checks the WSLg X0 socket.

```sh
sudo apt-get update
sudo apt-get install make clang lld llvm nasm mtools python3 python3-cryptography libargon2-1 ovmf qemu-system-x86 qemu-system-gui libslirp0
sudo apt-get install git tar gzip coreutils libclang-rt-18-dev xvfb xauth openbox xdotool libxfixes3 x11-xkb-utils xkb-data
umask 077
make verify
make -j8 images
make test
make reproducible
python3 scripts/launcher.py manifest
```

The first install line covers the normal build and graphical deployment. The second adds source management, archive, sanitizer and private display tools. Bash runs the shell drivers. For exact versions, see the [verified environment](../ENVIRONMENT.md#stage-1-reproduction-versions). APT uses available Ubuntu updates. Preserve the recorded toolchain for binary comparisons. No package download is part of the guest build.

- Make verifies SHA-256 manifests in `vendor/limine` (8.7.0), `vendor/lwip` (2.2.1) and `vendor/crypto` (BearSSL 0.6 and Monocypher 4.0.2). Use the distributed archives, including their filtering and notices. `assets/atlas` contains the offline MallUI masks. The Ubuntu Font Licence is in `assets/font-license`. See [terms](PUBLICATION.md#included-software). Optional host tools for academic output include Pandoc 3.1.3, python-pptx 1.0.2, python-docx 1.1.2, Pillow 11.3.0, lxml 6.0.2, XlsxWriter 3.2.9 and typing_extensions 4.15.0. The capture path uses FFmpeg with libx264. See [environment](../ENVIRONMENT.md) for the pinned imageio-ffmpeg 0.6.0 wheel, install commands and digest.
- Clang targets freestanding x86_64-elf. NASM produces ELF64, llvm-objcopy strips path-dependent assembly debug data and strips separate app copies for the initrd. llvm-ar assembles the libraries. LLD links both privilege levels. mtools writes an EFI FAT partition without mounting. QEMU uses Q35, one vCPU, read-only boot media and OVMF_CODE_4M.fd with a private copy of OVMF_VARS_4M.fd under `/usr/share/OVMF`.
- An extracted RC ZIP includes the images and a nested source archive. From its empty extraction directory, verify `sha256sum -c SHA256SUMS` after checking the trusted outer digest. Run `tar xzf MallOS-source.tar.gz`, then `cd MallOS`. Build as above and compare with `cmp build/server.img ../server.img` and `cmp build/workstation.img ../workstation.img`. For the prebuilt-only route use the [Windows install sequence](WINDOWS.md#installation-and-trust-boundary).
- A Git checkout is needed for release assembly. In a clean disposable checkout with current builds, `python3 scripts/release.py` produces a verified source and image set. `python3 scripts/release.py --submission` also needs the Office and recording outputs. `python3 scripts/portable.py --boot` packages a new local candidate only after the Windows test record and other inputs exist. The verifier checks the **current HEAD**. To check the retained ZIP use a matching 26bc536 checkout with matching build artifacts and sidecar. See [release procedure](RELEASE.md). Never rebuild over retained evidence.

## First issuance and operating commands

Only issue a new group in an unused tree. Without a local `.demo-accounts`, the issuer generates random credentials, independent authorities, per-node certificates and pins, and owner-only handouts. The first launch creates separate writable volumes. Use only the matching local handout. The first five entries are enabled and the sixth is disabled. The active role comes from authentication, independent of the station number.

| Purpose | Standard, Core + 3 | Complete, Core + 5 |
|---|---|---|
| New group once | `make provision` | `make provision-five` |
| Data and handout | `private/accounts.txt` | `private-five/accounts.txt` |
| GTK with simulator | `make mall` | `make mall-five` |
| Headless with simulator | `make mall-headless` | `make mall-headless-five` |
| GTK station LAN only | `make network` | `make network-five` |
| Headless station LAN only | `make headless` | `make headless-five` |
| Reopen a closed station | `make restart-workstation WS=2` | `make restart-workstation-five WS=6` |
| End the group | `make stop` | `make stop-five` |

Use a second terminal in the same project for simulator, restart and stop. Keep the launch terminal open. Core is 1 and workstations are 2–4 or 2–6. Closing one workstation preserves the others. A restarted station requires sign-in. Closing Core or stopping the group ends the relay, simulator and guests. This is orderly VM cleanup with journal recovery. There is no guest desktop shutdown service.

- `make mall PROFILE=balanced`, `make mall-five PROFILE=quality` and `make mall-five PROFILE=performance` select renderer policy. Quality uses full motion resolution. Balanced can halve motion resolution following slow rendering. Performance starts with reduced motion and detail, with lower resolution during movement. Local preferences also matter. Access checks and simulation scope are unchanged.
- `ACCEL=auto` probes KVM and falls back to TCG. Use `make mall-five ACCEL=tcg PROFILE=performance` for software execution or `make mall ACCEL=kvm` with working KVM. Core RAM is 192 MiB. Each station gets 128 MiB on KVM or 160 MiB on TCG. Allow additional host memory.
- `POINTER=absolute` is the GTK default. Try `make mall POINTER=ps2` for relative input. `INTERVAL=1` is the default simulation period in seconds, valid from 0.25 through 1. Use `MALL_DIR` for standard network, mall, stop and restart. `FIVE_DIR` selects the larger profile for issuance, launch, restart and stop. Standard issuance always creates `private`. `WORKSTATIONS` defaults to 3 for standard issuance and station-only network launches. Mall launch sizes are fixed.
- `make standalone-core` and `make standalone-station` use the provisioned default profile separately. `make run` aliases `make run-server`. That and `make run-workstation` boot without a NIC with legacy 4 MiB data media under `disks/`.
- For a deliberate authorized credential change only, first stop and back up both profiles. `make update-accounts` uses the private input and authenticated maintenance flow in [Network](NETWORK.md#development-passwords). Never use issuance as repair. Keep CA material, node bundles, handouts, verifiers, pending updates and disks together and outside Git.

### Simulator controls

The following are literal targets. Prefix each with `make` and invoke one at a time. All simulator controls use **MALL_DIR**, including `make camera-loss MALL_DIR=private-five` and `make camera-restore MALL_DIR=private-five`. Use the same directory on both commands. An explicit `DEVICE` must identify a compatible simulated anchor, for example `make energy-peak DEVICE=122` followed by `make energy-normal DEVICE=122`.

| Scope and default ID | Targets |
|---|---|
| Entire field generator | `stop-simulators`, `simulators` |
| Camera 10 | `camera-loss`, `camera-restore` |
| Staff door 11 | `door-forced`, `door-held`, `door-normal`, `door-fail`, `door-timeout` |
| Reachability, default 11 | `device-offline`, `device-online` |
| Meter 116 | `energy-normal`, `energy-peak`, `energy-warning`, `meter-offline`, `meter-online` |
| Lights 117 | `light-offline`, `light-online`, `light-fail`, `light-timeout`, `light-normal` |
| PA 118 | `pa-offline`, `pa-online`, `pa-fail`, `pa-timeout`, `pa-normal` |

Source of IDs and allowed combinations is `scripts/mall.py` → `facilities` and `scripts/scenario.py` → `parse`, `send`. Stopping generators can create many durable incidents. Use disposable groups. Never attach real devices or life-safety equipment.

### Build and verification target index

Each code span in the following table is a Make target. Prefix it with `make`. Use a fresh test tree. The index covers the remaining named phony targets, including internal FORCE. File rules such as `make build/check.img` are also used by the test drivers.

| Area | Targets and scope |
|---|---|
| Build | `all` (default two boot images), `kernel` (ELF), `images` (also test images), `verify` (vendor hashes), `reproducible` (two additional clean builds) |
| Build maintenance | `clean` deletes the entire build directory including local evidence. Use only in a throwaway tree. `FORCE` refreshes the scheduler duration rule internally. |
| Boot and persistence | `test` (roles, invalid role and probe), `stress` (longer scheduler run), `recovery`, `negative`, `storage`, `database`, `persistence`. Restore normal images with `make -j8 images` after stress. |
| Protocol and isolation | `ethernet`, `transport`, `sockets`, `cluster`, `networking`, `crypto`, `tls`, `protocol`, `core`, `auth`, `roles`, `registry`, `sessions`, `presence`, `events`, `audit`, `security` |
| Deployment | `launch-test`, `gui`, `pointer-test`, `account-test`, `regression` (base suite through GUI) |
| Mall and field | `domain-test`, `gateway-test`, `isolation-test`, `operations-test`, `m5-gui`, `m5-sync`, `mall-launch-test`, `m5-integration` |
| Extended operations | `lifecycle-test`, `report-test`, `m6-services`, `m6-gui`, `m6-sync`, `m6-mixed`, `profile-test`, `m6-integration` |
| Renderer and scheduling | `raster-test`, `scheduler-lab` |

The full driver is `ACCEL=kvm bash scripts/verify_m7.sh` or `ACCEL=tcg bash scripts/verify_m7.sh`. The issued-profile stage needs both stopped test profiles. Preserve assertions, use separate trees and leave time for all stages. The one-hour exercise is separate. Use [verification instructions](../ENVIRONMENT.md#m7-verification) when required. The [Stage 1 report](FINAL_STAGE_1_REPORT.md) records the tests actually rerun.

## Windows and PowerShell

Requires a local 64-bit Windows session, .NET Framework 4.x with Windows Forms, Drawing and Web Extensions, WSL 2, Ubuntu 24.04, WSLg, interop and the Linux runtime above including libslirp0. `bash scripts/windows.sh` in a disposable development checkout builds `build/windows/MallOS.exe` with Framework64 v4.0.30319 csc.exe, preserving an existing output ini. Keep the unsigned PE and trusted ini together. Never disable Windows protections. `windows/MallOS.ini` defaults to `Distro=Ubuntu-24.04` and `Project=~/Projects/MallOS-M72`. Match the exact installed name and trusted Linux home path, using letters, digits, underscores, hyphens, dots and slashes without traversal or spaces.

PowerShell from a Windows-local controller folder, before opening any WSL path, can check the following.

```powershell
wsl.exe -l -v
(Get-FileHash -Algorithm SHA256 .\MallOS.exe).Hash
Get-Content .\MallOS.ini
```

For an ordinary launch use `.\MallOS.exe` or double-click in Explorer. The [Windows acceptance record](FINAL_STAGE_1_REPORT.md#windows-acceptance) covers the physical Explorer gesture (05.80) and cold WSL startup (05.81). Both passed on 30 December 2026. The [manual procedure](FINAL_RELEASE_CHECKLIST.md) uses a designated disposable installation. Do not point a test at an issued profile.

| Control | Action or observation |
|---|---|
| Standard / Complete | Select four / six VMs. Complete and Balanced are initially selected. Switching size selects the group to inspect. |
| Quality / Balanced / Performance | Select while stopped. The running group's mode and IDs appear under Live Status. |
| Launch MallOS / Stop group | Start the selected group or request its shutdown. Launch is disabled while active. Closing the controller keeps the VMs running. Reopen and select the same size. |
| Workstation selector / Restart | WS-02 through WS-04 or WS-06. Restart can close a live station first. Unsaved form input is lost. |
| Diagnostics / Refresh | Validate prerequisites, manifest and private media, inspect recent launcher output, or re-read state. Automatic status polling is every five seconds. |
| Rebuild | Development only. Stop both groups first. Runs Make and refreshes the manifest. Does not provision users. |
| Project folder / Documentation / Logs | Request Explorer at the installation, its docs or build/launcher directory. Folder-window appearance needs a desktop observation. |

The Linux bridge takes a workstation count of 3 or 5. From a configured disposable WSL installation use `python3 scripts/launcher.py status 3`, `python3 scripts/launcher.py diagnostics 5`, `python3 scripts/launcher.py start 5 balanced`, `python3 scripts/launcher.py restart 5 balanced 6` and `python3 scripts/launcher.py stop 5`. Wait for Running before restart. The manifest and rebuild actions require both groups stopped. For bridge implementation see `windows/MallOS.cs` (Config, Request, Run), `scripts/launcher.py` (validate, state, start, restart, perform) and `scripts/network.py` (run, start_requested, LiveLAN.closed).

## VS Code in WSL

Open the project root in a WSL window. Choose **Tasks → Run Task**. Each task name begins with `MallOS · ` followed by the text below. Both files use workspace-root paths. The process tasks do not issue credentials.

| Name in .vscode/tasks.json | Process and dependency |
|---|---|
| Build images | `make -j4 all` |
| Build MallOS | Default build, depends on Build images and runs `python3 scripts/launcher.py manifest` |
| Launch standard | `make mall PROFILE=balanced` |
| Launch complete | `make mall-five PROFILE=balanced` |
| Launch balanced | `make mall-five PROFILE=balanced` |
| Launch performance | `make mall-five PROFILE=performance` |
| Launch quality | `make mall-five PROFILE=quality` |
| Stop standard | `make stop` |
| Stop complete | `make stop-five` |
| Regression tests | `make regression` |
| Diagnostics | `python3 scripts/launcher.py diagnostics 5` |

Run and Debug uses the Python Debugger extension (`debugpy`) with integrated terminal, `ACCEL=auto` and **MallOS · Build images** as pre-launch task. Pausing the relay interrupts traffic. Stop using the matching task. `.vscode/launch.json` defines these three configurations.

| Configuration | Python invocation and PROFILE |
|---|---|
| MallOS · 4 VMs · Balanced | `python3 scripts/network.py --mall --workstations 3 --directory private`, balanced |
| MallOS · 6 VMs · Balanced | `python3 scripts/network.py --mall --workstations 5 --directory private-five`, balanced |
| MallOS · 6 VMs · Performance | Same six-VM arguments, performance |

## Guest navigation and authorization

The simulated mall is Tideway Arcade with B1 Parking, Ground, First and Second, 30 shops and 76 fictional endpoints. The site catalog comes from `scripts/mall.py`. The station LAN is 10.77.0.0/24 with Core on .1 port 8443. The separate 10.78.0.0/24 simulator LAN reaches only Core on .1 port 9000 via restricted local loopback forwarding. Core authenticates, authorizes, journals, publishes filtered events and mediates device operations. See [topology](NETWORK.md#topology-and-authority) and [security](SECURITY.md).

Sign in → role-specific Overview → left rail in the order below. The menu button collapses it. The top bar shows connection, station, UTC, notifications, settings, identity and Log out. The bell shows eligible cases or recent activity. The gear or identity opens Settings. Save workstation preferences persists sidebar width, motion, performance, initial 3D mode, projection, quiet badge and Graphite/Midnight appearance on that station.

| Screen | Implemented path and main sources |
|---|---|
| Overview | Role dashboards, current totals and shortcuts in `user/dashboard.h` and `user/center.c`. |
| Floor map | 2D plan and native 3D digital twin. Select floor, zone, layer or search. All layers, Shops, Cameras, Doors, Energy, Lighting, PA and Open incidents are filtered by access. See `user/twin.h` and `user/raster.c`. |
| CCTV | 24 synthetic feeds, grid, preview, enlarged view, loss and audited replacement of the latest private Core still at `/data/frame.ppm`. See `user/preview.h` and `user/core.c` export_frame. |
| Doors | 28 simulated staff doors. View state, review and confirm permitted lock/unlock commands. Distinguish pending, confirmed, failed and unknown outcomes. See `user/gateway.c` dispatch_device. |
| Incidents | Open, acknowledge, locate, inspect history and resolve after clearing the cause, subject to role. See `user/center.c` and `user/gateway.c`. |
| Shops | Search and filter listings, view opening information and edit authorized contacts, hours or status. See `user/mall.c` directory_page and edit_listing. |
| Energy | Eight common-area meters, instantaneous power, threshold alerts, peak and history at 60, 600 or 3600 seconds. Show gaps and unavailable data. See `user/power_view.h` and `user/energy.c` energy_receive and energy_query. |
| Lighting | Eight zones, brightness, weekly UTC rule per zone, demo window, manual hold and Resume. See `user/controller_view.h` and `user/schedule.c` edit_timer and poll_timers. |
| PA zones | Eight zones, template selection, review, confirmation and simulated silent progress. See `user/controller_view.h` and `user/gateway.c` field_poll. |
| Inventory | Tenant products, categories, stock adjustment, reorder alerts, movements and zero-stock archival. See `user/stock_view.h` and `user/inventory.c` stock_page and change_stock. |
| Reports | Role-filtered snapshots and bounded history in `user/report_view.h`, `user/report_math.h` and `user/activity.c` activity_page. |
| Administration | Accounts, Workstations, Audit log and Device registry on map. Manage access requires administrator reauthentication. See `user/administration.h` admin_action and `user/core.c` manage. |

**Effective access** follows `user/permissions.h` rights, `user/db.h` facility_access, `user/center.c` permitted, service checks in Core and `user/events.c` visible. A visible marker alone grants no command. All roles have Overview, Floor map, directory browsing and scoped Reports.

| Role | Additional access and boundaries |
|---|---|
| Administrator | CCTV and still export, door control, incident management, shop edits, energy, lighting rules and PA commands. Accounts, workstation access and audit. No private stock access. |
| Mall Manager | CCTV viewing without export, door and lighting observation, energy, PA commands, incident management, shop edits and station availability reporting. No Administration screen or stock access. |
| Security Operator | CCTV with export, door and PA commands, authorized incident handling. No meter, lighting, stock or registry access. |
| Facilities Operator | Limited door availability, facilities incidents for viewing, energy, lighting controls and schedules, PA viewing. No camera, door command, PA command or stock access. |
| Tenant | Public directory and own contact edits, own inventory, alerts and movements. No device control or common-area energy screen. No tenant meters are installed. |

Five role definitions are fixed. An administrator can assign an existing role to another account, set the tenant unit where applicable, or change enabled status. This can end live sessions. The current identity is protected. Creating custom permission sets or enrolling new physical devices is outside the UI.

Report labels from `allowed_report` in `user/report_view.h` are Operations, Device availability, Incident history and Announcement history for non-tenants within their scopes. CCTV availability and Door activity exclude Facilities. Energy and peak, Lighting activity and Schedule execution exclude Security. Station availability is for Administrator and Manager only. Tenant reports are Inventory summary, Low and empty and Stock movements for the assigned unit.

### Input reference

- Use Tab / Shift+Tab to traverse controls, Up / Down on action controls and Enter or Space to activate. In text fields, click to position, drag to select, type to replace, use Left / Right or Backspace. On sign-in, Tab to password, hold the eye briefly to reveal, Enter to submit or Escape to clear.
- Release on the same enabled button to act. Wheel or Page Up / Page Down moves eligible lists. Wheel over the stock movement region pages movements. Drag the level slider or use Left / Right when focused. Escape dismisses a menu, drawer, confirmation, editor or enlarged view first. From the main view it signs out.
- In 3D, left-drag rotates and tilts, right- or middle-drag pans, wheel zooms. A four-pixel displacement becomes a drag. Click picks the visible object. Orbit 360 can be stopped. Reset, Perspective/Ortho, Explode/Assemble, Gap −/+, floor isolation, Next match and 2D floor plan use the existing catalog. Commands require separate authorization and confirmation.
- GTK Ctrl+Alt+F toggles fullscreen. With PS/2 click to grab and Ctrl+Alt+G toggles capture. The absolute guest arrow tip marks the hit point. See `user/ui.c` dispatch, `user/shell.c` application, `user/center.c` center_event and `user/twin.h` gesture3.

## Project map

All tracked directories at the tested revision are represented below. The root has five tracked files. Git metadata and runtime output are separate. In a Git checkout `git ls-tree -r --name-only 26bc536` enumerates the exact 479-file RC source list.

```text
.
├── .gitignore  AGENTS.md  ENVIRONMENT.md  Makefile  README.md
├── .github/
│   └── workflows/          boot.yml, Ubuntu TCG CI
├── .vscode/                tasks.json and launch.json
├── assets/                 atlas, font-license and station
├── boot/                   limine.conf
├── docs/                   specification, logs, architecture, APIs, reports and guides
│   └── evidence/
│       ├── m4/
│       │   └── pointer/
│       ├── m5/
│       ├── m6/
│       ├── m7/
│       │   ├── before/
│       │   ├── operations/
│       │   └── twin/
│       ├── m71/
│       └── m72/
│           ├── before/
│           ├── operations/
│           └── twin/
├── kernel/                 supervisor, memory, storage, networking and tasks
│   ├── arch/
│   │   └── x86_64/         entry.asm, linker.ld, apic.c and cpu.c
│   ├── drivers/             block, display, net, ps2, serial and vmmouse
│   ├── include/             internal headers and abi.h
│   └── port/                freestanding headers and lwipopts.h
│       └── arch/            cc.h
├── scripts/                image builders, provisioning, relay, simulator, QA and packaging
├── tests/                  proto.c, raster.c and reports.c
├── user/                   Ring 3 code, UI components, protocols and linker.ld
├── vendor/
│   ├── crypto/              library archives, terms and hashes
│   ├── limine/              BOOTX64.EFI, protocol header, terms and hashes
│   └── lwip/                source archive, terms and hashes
└── windows/                MallOS.cs, MallOS.ini and Smoke.cs
```

Local-only items include `build/` (artifacts, tests, release and inspection records), `disks/` (legacy standalone volumes when used), `private/`, `private-five/` and optional `.demo-accounts`. Inside a fresh profile, `ca.pem` is the private signing key, `ca.der` the certificate, `accounts.bin` the initial verifier set, `accounts.txt` the private handout, and numbered .node and .raw files the identity bundles and persistent disks. Control files .stations, .field and .stop are transient. Do not mix issuances or ship any of these.

### Thirteen OS concepts and source entry points

Use [OS concepts](OS_CONCEPTS.md), [architecture](ARCHITECTURE.md) and [system calls](SYSCALLS.md) for explanations and boundaries. Test names in this table are Make targets.

| # | Concept | Source and function | Demonstration |
|---|---|---|---|
| 1 | Boot | `scripts/image.py` build, `boot/limine.conf`, `kernel/boot.c` kernel_main | test checks both roles and invalid selection |
| 2 | Kernel architecture | `kernel/arch/x86_64/entry.asm`, `kernel/arch/x86_64/cpu.c` cpu_init and `kernel/syscall.c` syscall | test for Ring 3 entry, return and denial |
| 3 | Processes | `kernel/elf.c` spawn and `kernel/process.c` process_new, terminate, collect | test process ownership and fault containment |
| 4 | Threads | `kernel/task.c` thread_start, user_thread, reap, thread_test | test stack and register preservation, slots and cleanup |
| 5 | Scheduling | `kernel/task.c` schedule, scheduler_test, scheduler_lab | stress and scheduler-lab |
| 6 | Memory management | `kernel/physical.c` frame_alloc, `kernel/virtual.c` translate, `kernel/heap.c` kmalloc and kfree | test controlled faults, exhaustion and reclamation |
| 7 | Interrupts | `kernel/arch/x86_64/apic.c` route_timer and eoi, `kernel/arch/x86_64/cpu.c` interrupt | test PIT, interrupt vectors and exceptions |
| 8 | Device and I/O management | `kernel/device.c` transfer and device_irq, `kernel/drivers/vmmouse.c` vmmouse_init | pointer-test and storage |
| 9 | Filesystems | `kernel/initrd.c` initrd, `kernel/vfs.c` file_call, `kernel/mallfs2.c` mount_v2 | storage, recovery and database |
| 10 | Networking | `kernel/stack.c` stack_poll, `kernel/sockets.c` socket_call, `user/tls.c` tls_start | networking, tls and presence |
| 11 | IPC | `kernel/ipc.c` ipc and ipc_check, `kernel/virtual.c` page_share | test channel delivery and mapping cleanup |
| 12 | Synchronization | `kernel/sync.c` spin_lock, down, up, wait_condition and sync_test | test controlled race and locked counter on one CPU |
| 13 | Protection | `kernel/user.c` ring_test, `kernel/process.c` copy_user, `user/auth.c` authenticate, authorize, expired | negative, security and operations-test |

Trace an authenticated action from `user/shell.c` application through `user/center.c` center_event, `user/client.c` send_change and client_poll, `user/wire.c` and `user/core.c` handle. `user/db.c` database and commit_records implement replay and durable updates. `user/events.c` next_event_after selects eligible notifications. `user/console.h` show_console and `user/metrics.h` supply local diagnostics. See [MallProto](MALLPROTO.md) and [MallDB](DATABASE.md).

For graphics, follow `user/center.c` center_draw, `user/twin.h` twin_draw and `user/raster.c` begin3, triangle3 and pick3. The software renderer stores depth and object ID together so a click selects the visible surface. The 2D plan remains available. See [renderer](RENDERER.md) and [MallUI](MALLUI.md).

### Scheduler comparison

Run `make scheduler-lab ACCEL=kvm` or `make scheduler-lab ACCEL=tcg`. The three boot-only roles use six real threads per batch and three batches per boot. Nine boots per accelerator yielded 162 jobs each. M7.2 KVM and TCG archives match byte for byte. The values below are three-boot means from the recorded workload. Times are milliseconds of delivered guest ticks (2 ms each). See [method and full statistics](SCHEDULER.md) and `scripts/scheduler_lab.py` summarize.

| Load | Policy | Ready wait | Turnaround | First response | Switches | Jain index |
|---|---|---:|---:|---:|---:|---:|
| CPU | FCFS | 300.0 | 420.0 | 300.0 | 7 | 0.671 |
| CPU | RR | 600.0 | 720.0 | 20.0 | 97 | 1.000 |
| CPU | MLFQ | 581.7 | 701.7 | 20.0 | 115 | 1.000 |
| Mixed | FCFS | 377.3 | 537.0 | 375.7 | 48 | 0.572 |
| Mixed | RR | 164.3 | 324.0 | 17.7 | 80 | 0.927 |
| Mixed | MLFQ | 122.3 | 282.0 | 10.3 | 95 | 0.863 |
| Periodic | FCFS | 18.7 | 224.0 | 8.3 | 63 | 0.992 |
| Periodic | RR | 18.7 | 224.0 | 8.3 | 63 | 0.992 |
| Periodic | MLFQ | 20.0 | 225.3 | 6.3 | 85 | 0.989 |

Normal boots use four-level MLFQ with 1/2/4/8-tick budgets and a 64-tick boost. RR uses a four-tick slice in the lab. MLFQ gave the quickest mixed response at the cost of more switches than RR. FCFS minimized CPU-only mean turnaround. Periodic sleep models waiting. These trials do not establish general starvation freedom or multicore performance.

## Evidence locator

Use [the gallery](M72_REPORT.md) for captioned guest and Windows images and [the demo](DEMO.md) for presentation order. The following names are relative to `docs/evidence/m72/`.

| Subject | Files |
|---|---|
| Boot, appearance and roles | `boot.png`, `login.png`, `midnight.png`, `m6-dashboard-admin.png`, `m6-dashboard-manager.png`, `m6-dashboard-security.png`, `m6-dashboard-facilities.png`, `m6-dashboard-tenant.png`, `m6-settings.png`, `m6-notifications.png` |
| Windows | `idle.png`, `standard.png`, `complete.png`, `reopened.png`, `dependency.png`, `missing.png` |
| Floor and twin | `twin/2d.png`, `twin/building.png`, `twin/rotated.png`, `twin/exploded.png`, `twin/ground.png`, `twin/layers.png`, `twin/shop.png`, `twin/camera.png`, `twin/incident.png` |
| Under operations/ | `m5-grid.png`, `m5-export-confirm.png`, `m5-doors.png`, `m5-incident.png`, `m6-history.png`, `m6-lighting.png`, `m6-schedule.png`, `m6-pa.png`, `m6-directory.png`, `m6-inventory.png`, `m6-movement-report.png`, `m6-operations.png`, `delayed.png`, `after.png`, `soak-recovered.png` |
| Diagnostics, timing and trials | `hd-core.png`, `performance.json`, `trial-final.jsonl`, `scheduler-kvm.json`, `scheduler-tcg.json`, `soak-kvm.jsonl`, `soak-tcg.jsonl` |

The later private audit is under `build/MallOS-Final-Verification/`. Start with `00_START_HERE/FINAL_VERIFICATION_REPORT.md`, `ACCEPTANCE_MATRIX.csv`, `EVIDENCE_INDEX.csv` and `CONTACT_SHEET.html` in that directory. See 01_Windows_Launcher, 18_OS_Concepts, 20_Connection_Recovery, 21_Performance, 22_Regression_and_Security and 23_Reliability. These runs have different timings from the tracked gallery. Keep this archive and the new local test evidence private. The sanitized Office and video copies are in the retained RC payload. See [publication boundaries](PUBLICATION.md) before reusing assets.

## Operational limits and troubleshooting

| Symptom or limit | Procedure |
|---|---|
| Windows Check setup | Check distro spelling, INI location and trusted home path. Verify Python, GTK, OVMF, WSLg X0, deployment scripts and image hashes. Correct the cause, Refresh and run Diagnostics before launching. |
| Stale image manifest | Stop both groups. Compare images to trusted RC digests or reproduce from source. Refresh via `python3 scripts/launcher.py manifest` only after verification. |
| Busy, duplicate, missing disk or pending update | Check the matching group and logs. Never delete locks or recreate missing volumes. Complete authorized maintenance or restore the entire stopped group from a verified backup. |
| Slow or misaligned UI | Check accelerator, disk and CPU pressure. Try Performance, reduced motion or 2D. Restore window scaling or try relative PS/2. Logical workspace is 1280×720, with aspect-fit scaling and printable ASCII. |
| Stale or expired session | Wait for authenticated refresh. Check outcome before repeating a command. A lost TLS stream, revoked access or normal expiry requires sign-in or administrator action. Normal limits are 5 idle and 30 absolute guest minutes. Check time, certificate validity and lockout. |
| Storage failure | Preserve the failed copy and serial logs. Check storage health and contention. Restore a known-good complete copy offline. A host flush can exceed the VirtIO deadline. Never disable barriers or bypass replay validation. |
| Capacity and scope | Monitor the append-only audit and free blocks. No automatic pruning or external rollback anchor. Each unit has 64 lifetime product slots including archived items. No tenant billing, continuous CCTV recording, real PA audio or hardware control. |

Use [known issues](KNOWN_ISSUES.md), [network recovery](NETWORK.md), [backup and migration](DATABASE.md#m6-backup-and-migration-procedure) and the [Windows troubleshooting table](WINDOWS.md#troubleshooting-and-acceptance). Timing observations are host dependent. Treat this as an academic QEMU simulation on a trusted host.
