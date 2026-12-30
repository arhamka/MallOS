# MallOS development environment

## M4 build and run

The pinned sources are committed under vendor. On Ubuntu 24.04 the
required packages can be installed with the following commands.

```sh
sudo apt-get update
sudo apt-get install make clang lld llvm nasm mtools python3 python3-cryptography libargon2-1 ovmf qemu-system-x86 qemu-system-gui
```

Use Python 3.12 and a toolchain with llvm-ar and llvm-objcopy. QEMU
GTK is optional for the headless regression suite. The LAN uses Unix socketpairs,
signal handling, advisory directory locks and Linux /proc for the
launcher cleanup test. KVM requires host access to /dev/kvm. Select
ACCEL=tcg for an unprivileged alternative. Scripts create sparse data
volumes and need a writable temporary directory. Avoid running several
full suites simultaneously. See [the launcher guide](docs/NETWORK.md).

### Graphical input tests

Install the QEMU GUI package above and these additional Ubuntu packages
to verify desktop capture and scaled pointer coordinates.

```sh
sudo apt-get install xvfb xauth openbox xdotool libxfixes3
make pointer-test ACCEL=tcg
make account-test ACCEL=tcg
ACCEL=tcg python3 scripts/launchtest.py --gtk
```

Repeat with `ACCEL=kvm` where available. Tests start their own authenticated
1600 × 900 Xvfb desktop, use Openbox and XTEST through xdotool and inspect
cursor opacity through XFixes. They do not drive the operator's desktop.
Xvfb needs Linux abstract Unix sockets, XKB data and xkbcomp. The local
verification used QEMU 8.2.2 and Ubuntu packages for Xvfb 21.1.12,
xdotool 3.20160805.1 and Openbox 3.6.1. Those test dependencies were
extracted in an ignored build directory with the XKB tool path relocated
for the unprivileged run. Normal package installation uses the system
paths. No graphical session is needed for these tests. The credential test
uses temporary profiles, the existing libargon2 dependency and the
[local demonstration input](docs/NETWORK.md#development-passwords) if present.

## Initial environment audit (historical)

Verified on 19 December 2026 at approximately 13:54 PKT (UTC+05:00).

**All requested tools passed.** Ubuntu under WSL2 can build freestanding
x86-64 ELF files and boot OVMF using KVM or software emulation. **Limine**
is the outstanding dependency for the first MallOS boot described in the
[project specification](docs/PROJECT_SPEC.md).

## Host and repository

| Check | Verified result |
| --- | --- |
| Working directory and Git root | `pwd -P` and `git rev-parse --show-toplevel` both returned `/home/username/Projects/MallOS` on ext4. |
| Distribution | Ubuntu 24.04.5 LTS, `WSL_DISTRO_NAME=Ubuntu-24.04`. |
| Kernel and virtualization | `uname -r` returned `6.18.58.1-microsoft-standard-WSL2`. Architecture is `x86_64`. `systemd-detect-virt` returned `wsl`. |
| User | the local user, UID 1000. The WSL session includes group `kvm` (GID 993). |
| Repository | Branch `main`, no commits or remotes. Git user name and email are configured. |
| Specification | `docs/PROJECT_SPEC.md` is readable and untracked, 99,159 bytes and 1,640 lines. Section 11 specifies the toolchain and UEFI boot path. |

## Tool verification

All listed executables resolved under `/usr/bin`. Versions were checked
directly with each tool or, for OVMF, with `dpkg-query`.

| Tool | Version | Test passed |
| --- | --- | --- |
| GCC | 13.3.0 | Compiled a temporary C object with target `x86_64-linux-gnu`. |
| Clang | 18.1.3 | Compiled freestanding C with `--target=x86_64-elf -ffreestanding -mno-red-zone -nostdinc`. |
| NASM | 2.16.01 | Produced an ELF64 object with `nasm -f elf64`. |
| LLD | 18.1.3 | `ld.lld -m elf_x86_64` linked both cross-target objects without host libraries. `readelf` confirmed an x86-64 ELF64 executable with no interpreter. |
| GNU Make | 4.3 | Built the temporary GCC target from CMake-generated Makefiles. |
| CMake | 3.28.3 | Configured a temporary C project using the Unix Makefiles generator. |
| QEMU x86-64 | 8.2.2 | `qemu-system-x86_64` booted a headless Q35 VM in both accelerator modes. |
| OVMF | 2024.02-2ubuntu0.10 | Serial output showed `UEFI Interactive Shell v2.2` in both runs. |
| GDB | 15.1 | Disassembled the test ELF and separately read `rip = 0xfff0` from a paused QEMU VM through its GDB stub. |
| Git | 2.43.0 | Read repository root, branch, status and configuration. |
| Python | 3.12.3 | `python3` ran the temporary build, image and firmware tests. |
| xorriso | 1.5.6 | Created an ISO, extracted a test file and verified its contents byte for byte. |
| mtools | 4.0.43 | Formatted a FAT image with `mformat`, listed it with `mdir` and verified a file copied in and out with `mcopy`. |

## KVM and UEFI

The WSL host exposes Intel VT-x and has the `kvm` and `kvm_intel` modules
loaded. The device `/dev/kvm` is owned by `root:kvm` with mode `0660`.
Read and write checks passed as the local user without sudo. QEMU's `query-kvm`
returned both `present: true` and `enabled: true`.

| Execution context | Verified QEMU options | Result |
| --- | --- | --- |
| WSL user session | `-accel kvm -cpu host` | Hardware acceleration worked. The default CPU model issued an unsupported SVM warning during initialization. Using the host model cleared it. |
| Codex sandbox | `-accel tcg` | Software emulation worked. The sandbox hides `/dev/kvm`, so explicit KVM initialization failed there. WSL user permissions need no change. |

Both firmware tests used `/usr/share/OVMF/OVMF_CODE_4M.fd` read-only and
a separate writable copy of `/usr/share/OVMF/OVMF_VARS_4M.fd`. The VMs
had 256 MiB of RAM, no network and no OS image.

## Dependency and configuration notes

- **Limine is still needed for first boot.** No `limine` command or matching
  Ubuntu package was installed. The repository, `/usr/share`, `/usr/local`,
  `/opt` and `~/.local` contained no Limine files or `BOOTX64.EFI`.
  Obtain the x86-64 UEFI bootloader and matching protocol header when
  boot work begins.
- **Use explicit cross-compilation settings.** The default GCC and Clang
  targets are Linux. Neither `x86_64-elf-gcc` nor `x86_64-elf-ld` was on
  `PATH`. The tested Clang and LLD combination satisfies the specification's
  cross-compiler requirement.
- **Use `python3`** in host scripts. The unversioned `python` command is absent.

All test artifacts were temporary. No packages, permissions or system
settings were changed. No MallOS code or boot image was created or tested.

## M2 update

The notes above describe the initial audit. Limine v8.7.0 is now
vendored and checked by Make. M2 requires no new packages. The existing
Clang, LLD and NASM build separate freestanding user ELFs and embed them
in the kernel. QEMU uses a single virtual CPU with xAPIC, IOAPIC,
ACPI MADT, PIT, NX and FXSAVE support. The test profile remains Q35,
256 MiB and no network. TCG runs inside the sandbox. KVM runs with
authorized host execution and `-cpu host`.

The image builder fixes the FAT serial, UTC timezone and mtools
SOURCE_DATE_EPOCH. Repeatability is checked in the same checkout and
toolchain. Debug records can include absolute paths. See
[the M2 test report](docs/TEST_REPORT.md).

## M3 update

M3 uses the M2 build and QEMU packages. The data device uses the
transitional PCI VirtIO transport with FLUSH. Fault injection requires
QEMU blkdebug. No physical disk, loop device, root mount, NIC or system
package installation is required. Under this sandbox /dev/kvm is hidden.
Host authorization makes the existing KVM-enabled WSL session available.

The atlas and its license are checked in. To regenerate the atlas on the
audited host, install libcairo2 and fonts-dejavu-core (DejaVu Sans 2.37)
and run python3 scripts/font.py. Rendering library versions can change
the rasterized bytes. Normal builds take the exact asset from Git.

## M4 networking

GNU tar extracts the vendored [lwIP release](vendor/lwip/README.md)
under build/lwip after checksum verification. Python 3 socketpair and
selectors drive the isolated test LAN. QEMU 8.2.2 uses a transitional
VirtIO NIC, socket netdev and inherited Unix stream descriptors. No TAP,
bridge configuration, privileged ports or host forwarding are required.

## M4 private platform

Python 3.12 tarfile data filters and llvm-ar build the pinned
[crypto libraries](vendor/crypto/README.md). Test nodes require QEMU
fw_cfg, an RTC set to UTC and RDRAND. The TCG LAN launcher selects
qemu64,+rdrand. KVM passes through the host CPU. A fresh private
48-byte OS random seed is provisioned separately for each VM launch.

The offline issuer uses Python cryptography (41.0.7 on the test host).
The library is not included in the guests. Provisioning needs no network
and private files are generated outside deterministic build outputs.

Offline account provisioning uses the host libargon2.so.1 via ctypes.
Guest verification uses the pinned Monocypher implementation. These
implementations must agree on Argon2id version 19 and the parameters
documented in [the security notes](docs/SECURITY.md).

## M5 verification

Use the existing toolchain and Xvfb setup. M5 additionally requires
QEMU user networking (libslirp) with restricted loopback forwarding.
No TAP, bridge, external device address or host network privilege
is needed. Each run uses independent temporary storage. Keep both
interactive groups stopped during profile-copy tests.

```sh
make -j8 images
export ACCEL=tcg
make stress
make -j8 images
make regression
make pointer-test account-test
python3 scripts/launchtest.py --gtk
make m5-integration
python3 scripts/mall_profiles.py
make reproducible
```

Repeat with ACCEL=kvm where available. M5 integration includes
domain-test, isolation-test, gateway-test, operations-test, m5-sync,
m5-gui and mall-launch-test. Run individually to inspect a specific
failure. GTK tests run on their own display. The issued-profile tests
use snapshot copies when available and disposable generated profiles
otherwise. No test should boot the original local data disks. QEMU
captures go to build/evidence/ACCEL and serial logs to build/ACCEL.
The separate mall_profiles.py run signs in all five roles, navigates
by GTK pointer under 250 ms telemetry, checks role-specific event
delivery and matches camera freshness transitions by sequence between
Core and Security. Allow the previous group to finish before starting
another to reduce disk contention during startup.

## M6 workstation lifecycle

With the X11 tools above, run `make lifecycle-test ACCEL=tcg` and on a
KVM host `make lifecycle-test ACCEL=kvm`. The test needs access to its
own QEMU processes under /proc. It uses the existing stdio monitor
pipe for screenshots and link changes. Window close is Openbox Alt+F4
on private Xvfb. The tests copy stopped profiles or issue temporary
ones. Captures go to build/evidence/ACCEL/lifecycle-*.png. No WSLg
interaction is involved.

To check deployment isolation additionally run
`ACCEL=tcg python3 scripts/profile_isolation.py` and repeat under KVM.
This separate headless test needs capacity for ten QEMU processes at
once. It issues two disposable profiles, stops the smaller one, checks
the six surviving PIDs and a new persistent door incident in the larger
group, then stops it and verifies both audit chains.

## M6 verification

Use the M5 dependencies and the private graphical test environment
above. Run from the repository root with both profiles stopped. Use
one deployment test at a time on a memory or I/O constrained host.

```sh
make -j8 images
export ACCEL=tcg
make regression
make stress
make -j8 images
make account-test pointer-test
python3 scripts/launchtest.py --gtk
make m5-integration
make m6-integration
make reproducible
```

Repeat with ACCEL=kvm where accessible. m6-integration runs
lifecycle-test, m6-services, m6-gui, m6-sync, m6-mixed and profile-test
serially. The service suite includes the native report calculation
fixture under Clang address and undefined behaviour sanitizers. GUI
scenes can be run separately via `python3 scripts/m6_gui.py controls`
or with energy, inventory, reports, layers or dashboards. The mixed
test samples child CPU and RSS using Linux /proc. The two-group test
briefly needs ten guests. Each guest has one virtual CPU. For the
current RAM settings see [network profiles](docs/NETWORK.md#choose-a-group).
For disposable test copies only, a local temporary
filesystem with adequate space can be selected with TMPDIR. Account
tests can hold two complete profiles, over 1.25 GiB of raw volumes.
Never put a persistent deployment or its backup on volatile storage.

## M7 typography and baseline

Normal builds include the exact font masks from Git. Optional regeneration
requires Ubuntu 24.04 fonts-ubuntu, fontconfig and libcairo2. Run
`python3 scripts/font.py` and check the resulting atlas against Git.
The script pins the installed input font by SHA-256. See
[the MallUI notes](docs/MALLUI.md). The earlier DejaVu procedure
applies only to the M3–M6 revisions.

Use `ACCEL=tcg python3 scripts/display_latency.py` and repeat with kvm.
It uses the same private X11 tools as the pointer tests, two new
disposable guests and a 250 ms simulator. Allow a clean desktop within
the private X server. The measurement includes the host input and
framebuffer capture path.

## M7 graphics checks

After building images, use the M6 test environment and both ACCEL
values. Run make raster-test and the following on disposable guests.

```sh
python3 scripts/shell_test.py
python3 scripts/twin_test.py
python3 scripts/orbit_test.py
```

For an additional real WSLg X11 check, run
`GDK_BACKEND=x11 python3 scripts/gtk_display.py` from that desktop.
It opens a temporary station and checks the mapped window and secure
login. Input injection remains exclusive to private displays.

## M7 recording tools

The optional recording uses real framebuffer dumps after sign-in on a
dedicated Xvfb display. The account, disks and credentials are temporary.
Install an FFmpeg executable with libx264 or use the verified local
Python wheel on Linux x86-64. The FFmpeg binary is a host tool only.

```sh
mkdir -p build/recording-tools
python3 -m pip download --only-binary=:all: --no-deps -d build/recording-tools imageio-ffmpeg==0.6.0
wheel=build/recording-tools/imageio_ffmpeg-0.6.0-py3-none-manylinux2014_x86_64.whl
echo "c7e46fcec401dd990405049d2e2f475e2b397779df2519b544b8aab515195282  $wheel" | sha256sum -c - &&
    python3 -m pip install --no-index --no-deps --target build/recording-tools "$wheel"
export FFMPEG="$PWD/build/recording-tools/imageio_ffmpeg/binaries/ffmpeg-linux-x86_64-v7.0.2"
make -j8 images
ACCEL=kvm python3 scripts/record_demo.py
```

The driver checks the QEMU display size, selections, incident delivery,
absence of commands and complete video decode. Inspect build/recording/
for the MP4 and chapter times. The capture rate is 10 Hz. Run orbit_test.py
separately to measure actual dynamic drawing speed.

## M7 verification

Use the same Ubuntu packages and permissions as M6. Install the Clang
sanitizer runtime matching Clang for the host C probes. Prepare a
private Xvfb, xauth, Openbox and xdotool environment as above. This
checkout's WSL verification used `source build/xtest/env` for the
locally extracted X11 packages. Omit that line with normal system
packages. Leave both issued groups stopped. Use a writable directory
on a Linux filesystem. Run from the source root.

```sh
export ACCEL=kvm
bash scripts/verify_m7.sh
python3 scripts/reliability.py
```

Repeat with ACCEL=tcg. The driver writes a stage log and appends each
successful stage to build/m7-final-$ACCEL/progress.txt. It stops at
the first failure. The issued-accounts stage runs when both local
profiles exist. A checkout without them can test fresh groups but
cannot reproduce the existing-profile evidence. Both account paths
use temporary media. Rebuild normal images after any interrupted
stress run. Never run two build drivers in the same tree.

The optional WSLg smoke check is `DISPLAY=:0 GDK_BACKEND=x11
python3 scripts/gtk_display.py` with the current ACCEL. It needs
the active WSLg X server and injects no desktop input. The rest of
the GUI suite uses isolated X servers. For a short instrumentation
check use `python3 scripts/reliability.py --rehearsal`. Only the
default mode performs the actual continuous hour. A fresh deployment
and random keys are created per exercise. The operator does not need
to start a profile or simulator. Save the entire JSONL file named at
startup, including the audit row after shutdown and reboot.

## Academic outputs and packaging

Run `python3 scripts/media_test.py` to exercise the Office privacy
checks. Review the final screenshots, every frame, slide text and Office
parts before distribution. The capture tool compares decoded frames
before and after removing encoder metadata. See docs/PUBLICATION.md.

Use Pandoc 3.1.3 and Python 3.12 with the following host-only packages.
Run from the source root after the evidence is available. The report
source is docs/ACADEMIC_REPORT.md. The editable deck is composed from
the slide text in scripts/academic.py and the measured evidence under
docs/evidence/m72. The script checks both finished Office archives and
the positions of slide shapes. Local formatting can vary with font
substitution in the reader's office software.

```sh
python3 -m pip install --only-binary=:all: --target build/academic-tools \
    python-pptx==1.0.2 python-docx==1.1.2 pillow==11.3.0 lxml==6.0.2 \
    XlsxWriter==3.2.9 typing_extensions==4.15.0
PYTHONPATH=build/academic-tools python3 scripts/academic.py
```

Use `python3 scripts/release.py` from a committed checkout for the
source and images. After the recording and academic builds, use
`python3 scripts/release.py --submission` for the complete local set.
The source tarball can rebuild the guest without a Git repository.
Only packaging itself needs the Git commit. Use the relative links
in the extracted docs directory when reading the handover.

## M7.1 Windows bridge

See [Windows setup, controls and VS Code tasks](docs/WINDOWS.md) and
[the six-guest performance report](docs/M71_PERFORMANCE.md). The default
is Balanced. From WSL use `make mall-five PROFILE=balanced` with an issued
profile. The native Windows controller uses verified prebuilt images.
Build it with `bash scripts/windows.sh`. Keep the resulting MallOS.exe
and MallOS.ini together. No global WSL changes are required on the lab host.

For the interactive checks use WSLg, the X11 helpers and a stopped
issued profile. The driver makes sparse, locked copies. Each label
gets its own build/m71 directory. Run the following separately from
other builds. Retain the last audit check and zero process exit.

```sh
export DISPLAY=:0 GDK_BACKEND=x11
ACCEL=kvm python3 scripts/interactive.py guard-nav-final --guard --delay
ACCEL=kvm python3 scripts/interactive.py role-final --trial --sequential
ACCEL=tcg python3 scripts/interactive.py tcg30 --stress
python3 scripts/interactive_report.py --accel tcg build/m71/tcg30/data.jsonl
```

For the native Windows checks, use a WSL terminal with interop and
Windows TEMP access. The tests open actual windows and use only the
test application's window handles. Both deployment groups must be
stopped before testing copies. Keep the tested exe unchanged.

```sh
set -e
make -sj4 all
python3 scripts/launcher.py manifest
bash scripts/windows.sh
python3 scripts/launcher_test.py
python3 scripts/windows_test.py missing
python3 scripts/windows_test.py dependency
python3 scripts/windows_test.py run
sha256sum windows/MallOS.cs windows/MallOS.ini build/windows/MallOS.exe build/windows/MallOS.ini >build/windows/tested.sha256
```

The M7.2 academic generator uses the M7.2 captures and test evidence
in docs/evidence/m72. The M7.1 comparison frames are labelled separately.
After the two full regression runs, scripts/m7_results.py collects
the stage times, orbit samples, title latency and scheduler trials.
Run scripts/soak_report.py with both new JSONL paths before updating
the academic materials. Use `python3 scripts/portable.py` from a
clean checkout to package and independently rebuild the M7.2 RC ZIP.
Add --boot for both fresh deployment sizes on a WSLg desktop.

For a higher frequency run, append `--busy` to the stress command with
a new label. This requires at least 100 cycles. The additional KVM
control uses a separately issued group under its own one-hour policy.

```sh
ACCEL=kvm python3 scripts/interactive.py lab-retest --stress --lab
python3 scripts/interactive_report.py --lab build/m71/lab-retest/data.jsonl
```

This keeps the normal five-minute idle policy and uses new keys, fresh
volumes and the five credentials read from a locked copy. The lab
flag never edits an existing group or extends a running session.

## Reproducing the M7.2 comparison

Use the same installed toolchain, five-role snapshots and WSLg desktop
for both revisions. On each, build the guest pair, select KVM and run
`python3 scripts/interactive.py LABEL --guard --delay` with a distinct
label. Use the current benchmark reader on both builds. Repeat in
reverse order. For the memory-backed control, set TMPDIR to a writable,
executable tmpfs with space for the sparse copies. Check that the
temporary directory actually resolves there. Restore TMPDIR afterward.
Keep all console logs local. `python3 scripts/perf_report.py` takes the
result directories under build/m71 as arguments. These are still named
m71 for compatibility. Use `python3 scripts/interactive_test.py` to
check fragmented serial records, then `--trial --sequential` with the
interactive driver for the five-role exercise and station restart.

## Stage 1 reproduction versions

These Ubuntu 24.04 amd64 package revisions identify the tested build and
runtime. Use the install commands in the [inventory](docs/FINAL_DOCUMENTATION_INVENTORY.md#install-and-build).
Keep distribution updates enabled. For exact reproduction use a matching
isolated environment and compare the four digests in the [report](docs/FINAL_STAGE_1_REPORT.md).
The build consumes the pinned, checksum-verified vendor files offline.
No global APT, Windows or WSL settings need changing for these checks.

| Package | Tested revision |
|---|---|
| clang, lld, llvm | 1:18.0-59~exp2 |
| clang-18, lld-18, llvm-18, libclang-rt-18-dev | 1:18.1.3-1ubuntu1 |
| make, nasm, mtools | 4.3-4.1build2, 2.16.01-1build1, 4.0.43-1build1 |
| python3, python3.12 | 3.12.3-0ubuntu2.1, 3.12.3-1ubuntu0.19 |
| python3-cryptography, libargon2-1 | 41.0.7-4ubuntu0.4, 0~20190702+dfsg-4build1 |
| qemu-system-x86, qemu-system-gui | 1:8.2.2+ds-0ubuntu1.20 |
| ovmf, libslirp0 | 2024.02-2ubuntu0.10, 4.7.0-1ubuntu3.1 |
| git, coreutils, tar, gzip | 1:2.43.0-1ubuntu7.5, 9.4-3ubuntu6.3, 1.35+dfsg-3ubuntu0.5, 1.12-1ubuntu3.2 |
| xauth, xkb-data, libx11-6, libxfixes3 | 1:1.1.2-1build1, 2.41-2ubuntu1.1, 2:1.8.7-1ubuntu0.1, 1:6.0.0-2build1 |
| xvfb, openbox, xdotool, x11-xkb-utils (local test bundle) | 2:21.1.12-1ubuntu1.9, 3.6.1-12build5, 1:3.20160805.1-5build1, 7.7+8build2 |

Windows checks used PowerShell 5.1.26100.10248 and the Framework64
v4.0.30319 C# compiler (file version 14.8.10001.0). The GUI executable
from the RC is preserved separately from the fresh compilation.
