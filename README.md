<div align="center">

<img src="docs/graphite.svg" width="76" alt="MallOS logo">

# MallOS v1.0.0 — Graphite

**A bootable x86-64 operating system for a simulated shopping mall**

Project led by [Muhammad Arham Kashif](https://github.com/arhamka) · Repository owner **@arhamka**

[Download the kit](https://github.com/arhamka/MallOS/releases/download/v1.0.0/MallOS-v1.0.0-Graphite.zip) · [Quick start](docs/QUICK_START.md) · [User manual](docs/USER_MANUAL.md) · [Watch the 50-second tour](https://github.com/arhamka/MallOS/releases/download/v1.0.0/MallOS.mp4)

![Tideway Arcade in the native Graphite workstation, with four floors separated](docs/evidence/m72/twin/exploded.png)

</div>

When a camera loses its signal, Security needs to locate it, a manager needs to follow the incident, and a shop tenant should still see only their own stock. MallOS puts those tasks on separate virtual machines. One Core Server checks permissions, records actions and sends changes to the operators allowed to see them.

Each VM boots a custom kernel. The workstation draws its own desktop, floor plans and 3D model into a framebuffer. The fictional **Tideway Arcade** has four floors, 30 shops and 76 simulated devices. Use the same scenario to explore scheduling, isolation, recovery and live updates.

## Explore the building

| Orbit the building and separate floors | Isolate Ground and pick a visible object |
|---|---|
| ![Rotated building](docs/evidence/m72/twin/rotated.png) | ![Ground floor](docs/evidence/m72/twin/ground.png) |

Switch between the 2D plan and 3D twin, investigate synthetic CCTV faults, confirm door and lighting changes, track energy, preview silent PA announcements or review incidents and reports. Graphite and Midnight are selectable per station.

<details>
<summary>Five role dashboards and the Core console</summary>

| Administrator | Mall Manager |
|---|---|
| ![Administrator](docs/evidence/m72/m6-dashboard-admin.png) | ![Manager](docs/evidence/m72/m6-dashboard-manager.png) |
| **Security Operator** | **Facilities Operator** |
| ![Security](docs/evidence/m72/m6-dashboard-security.png) | ![Facilities](docs/evidence/m72/m6-dashboard-facilities.png) |
| **Tenant** | **Core Server** |
| ![Private inventory dashboard](docs/evidence/m72/m6-dashboard-tenant.png) | ![Core diagnostics](docs/evidence/m72/hd-core.png) |

</details>

## Run Graphite

**Windows 11 x64** · Download `MallOS-v1.0.0-Graphite.zip` and `SHA256SUMS` from the [release](https://github.com/arhamka/MallOS/releases/tag/v1.0.0). Follow the [first installation](docs/QUICK_START.md) to verify the kit, set up Ubuntu 24.04 under WSL 2 with WSLg, install QEMU and provision both groups. Keep the unsigned **MallOS.exe** beside **MallOS.ini**. Check the Linux path, double-click the EXE, select **Standard → Balanced → Diagnostics → Launch MallOS**. Use **Stop group** before exiting. The EXE controls the Linux installation.

**Ubuntu 24.04 desktop** · From a fresh terminal with Git installed, use an unused destination on a Linux filesystem. KVM is optional. QEMU falls back to TCG.

```sh
sudo apt-get update
sudo apt-get install make clang lld llvm nasm mtools python3 python3-cryptography libargon2-1 ovmf qemu-system-x86 qemu-system-gui
git clone --branch v1.0.0 https://github.com/arhamka/MallOS.git
cd MallOS
umask 077
make -j4 images
python3 scripts/launcher.py manifest
make provision
make mall PROFILE=balanced
```

From a second terminal in the project, privately read `private/accounts.txt` and sign in. Stop with `make stop`. For Complete, run `make provision-five` once, then `make mall-five PROFILE=balanced`. Use `private-five/accounts.txt` and `make stop-five`. Keep each group's keys, handout and disks together and private. Closing one workstation leaves its peers running.

[Windows setup](docs/WINDOWS.md) · [VS Code](docs/USER_MANUAL.md#6-work-in-vs-code) · [Guided demo](docs/DEMO.md) · [Build and recovery](docs/RELEASE.md)

## Inside MallOS

```text
3 or 5 workstations  ←── mutual TLS ──→  Core Server  ←── isolated LAN ──→  Simulator
MallShell · MallUI                     MallDB · MallFS                   24 cameras · 28 doors
2D · native 3D                         Roles · audit                     8 meters · 8 lights · 8 PA
```

- [Boot and kernel](docs/ARCHITECTURE.md) · OVMF and Limine load freestanding C and NASM. Ring 0 handles interrupts, paging, scheduling, VirtIO and the filesystem. Ring 3 services use [system calls](docs/SYSCALLS.md).
- [Network](docs/NETWORK.md) and [security](docs/SECURITY.md) · Core brokers every field operation, checks station and user identity, restricts tenant data and filters outgoing events. Python supplies the simulator and host tools. The Windows controller uses C# and Windows Forms.
- [13 OS concepts with tests](docs/OS_CONCEPTS.md) · Boot, kernel architecture, processes, threads, scheduling, memory, interrupts, device I/O, filesystems, networking, IPC, synchronization and protection.

## Measurements and limits

| Historical exercise on the retained binaries | Result |
|---|---|
| [Mixed scheduler workload](docs/SCHEDULER.md), mean first response | FCFS 375.7 ms · round robin 17.7 ms · MLFQ 10.3 ms |
| [Six guests on WSLg and KVM](docs/M72_REPORT.md), two moving scenes on memory-backed copies | 30.501 FPS per view |
| [Regression](docs/TEST_REPORT.md) and [endurance](docs/RELIABILITY.md) | 23/23 stages and one continuous hour on each of KVM and TCG |
| [Candidate acceptance](docs/FINAL_STAGE_1_REPORT.md) | 299/299 checks, including Explorer launch and cold WSL startup |

**Educational simulation only.** Performance depends on host load. Storage pressure can interrupt startup during a durable flush. Use a trusted host and isolated networks. CCTV is synthetic and PA has no audio. There is no certification for physical deployment, real equipment or life-safety use. [Known limits](docs/KNOWN_ISSUES.md) · [Release verification](docs/FINAL_RELEASE_REPORT.md)

## Credits and license

Thanks to the project group and contributors for their work on MallOS. Development, testing and documentation included AI assistance with OpenAI Codex. The Git history retains the recorded contributor credits.

[MIT](LICENSE) covers original MallOS code and documentation. Limine, lwIP, BearSSL, Monocypher and the Ubuntu Sans derivative keep their [own terms](docs/PUBLICATION.md). See the [environment guide](ENVIRONMENT.md) for LLVM, QEMU, OVMF and other host requirements.
