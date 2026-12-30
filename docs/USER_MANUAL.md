# MallOS | Complete User Manual

**v1.0.0 Graphite · Operator and installation guide**

This edition covers the verified private candidate v0.7.2-rc.1, revision `26bc536`. The version on the cover is the intended release. The Windows controller still identifies itself as M7.2.

**Project lead** · @arhamka

With thanks to the maintainers of Limine, lwIP, BearSSL, Monocypher, the Ubuntu fonts, LLVM and QEMU. See `THIRD-PARTY-NOTICES.txt` in the package for the distributed components and their terms.

![Tideway Arcade in the native MallOS renderer](evidence/m72/twin/rotated.png)

*The four floors of Tideway Arcade as seen from an operator workstation.*

## Contents

1. [Meet MallOS](#1-meet-mallos)
2. [System requirements](#2-system-requirements)
3. [Fresh installation on Windows](#3-fresh-installation-on-windows)
4. [Run with MallOS.exe](#4-run-with-mallosexe)
5. [Run from Ubuntu](#5-run-from-ubuntu)
6. [Work in VS Code](#6-work-in-vs-code)
7. [Accounts and login](#7-accounts-and-login)
8. [The Graphite interface](#8-the-graphite-interface)
9. [Mall operations](#9-mall-operations)
10. [Interactive 3D digital twin](#10-interactive-3d-digital-twin)
11. [Device simulation](#11-device-simulation)
12. [Multiple workstations](#12-multiple-workstations)
13. [Troubleshooting by symptom](#13-troubleshooting-by-symptom)
14. [Live demonstrations](#14-live-demonstrations)
15. [Master command reference](#15-master-command-reference)
16. [Project directory guide](#16-project-directory-guide)
17. [Backup, recovery and maintenance](#17-backup-recovery-and-maintenance)
18. [Quick reference and FAQ](#18-quick-reference-and-faq)

## 1. Meet MallOS

When a camera goes dark, Security needs its location, a manager needs to know who is handling the incident, and a shopkeeper should still be able to check stock without seeing the camera. MallOS gives each operator a different view of one fictional site.

Tideway Arcade has B1 Parking, Ground, First and Second, with 30 shops and 76 endpoints. A simulator generates camera pictures, readings and responses to commands. A simulated unlock changes data in this exercise only.

### What actually boots

Windows runs a controller. Ubuntu runs QEMU, which presents virtual hardware to each guest. Firmware in each machine loads a MallOS kernel. That kernel manages its own memory, scheduling, devices, files and protected programs. You can close a workstation, watch its connection disappear on Core and bring it back with its own disk.

Windows and Linux support general computing. MallOS boots into one of two dedicated roles. There is no general desktop, package manager or user command prompt inside MallOS. Its educational value is that a failed link, an authorization decision and a durable write are visible parts of a real booted system.

### Diagram 1 · Who talks to whom

```text
Windows   MallOS.exe + MallOS.ini
                 | wsl.exe
Ubuntu    local controller + QEMU + private volumes
                 |
          WS-02 ... WS-04  (through WS-06 on Complete)
                 | encrypted workstation LAN  10.77.0.0/24
          CORE 1 | sign-in, permissions, audit and storage
                 | separate device LAN        10.78.0.0/24
          simulator: 24 cameras + 28 doors
                     8 meters + 8 lights + 8 PA zones
```

Only Core mediates device operations. A station cannot contact an endpoint directly. The 2D map and native 3D view share the same IDs.

> Use a trusted computer and fictional data. Never attach real cameras, locks, speakers or safety systems. This teaching OS has finite logs, one CPU per guest, a single Core, development certificates and no independent production security certification. It cannot provide emergency response, continuous surveillance or billing.

## 2. System requirements

### Choose a host

Use an x86-64 PC with hardware virtualization enabled for WSL 2. Windows 11 x64 is the recommended Windows host. Microsoft lists Windows 10 build 19044 or later for Linux GUI apps. Use a supported, updated system with WSL 2, WSLg, Windows interop and .NET Framework 4.x including Windows Forms and Web Extensions. The Windows controller is x64 and unsigned.

The reference Linux environment is Ubuntu 24.04 amd64 with Python 3.12, QEMU 8.2.2, GTK, Q35, OVMF 4M firmware and LLVM 18. A graphical Linux host can use the terminal route directly. The EXE route requires Windows and WSLg. See `ENVIRONMENT.md` for exact package revisions.

| Profile | Core + stations | KVM guest RAM | TCG guest RAM |
|---|---|---|---|
| Standard | 1 + 3 | 576 MiB | 672 MiB |
| Complete | 1 + 5 | 832 MiB | 992 MiB |

These are configured totals. Core gets 192 MiB and each station gets 128 MiB on KVM or 160 MiB on TCG. Windows, Linux, QEMU, graphics and filesystem caches also need memory. The two boot images occupy 65 MiB each by logical length. Each sparse data disk can grow to about 129 MiB including metadata. Backups, tests and build trees take additional space.

### Suggested host budgets

| Host budget | Suggested starting point |
|---|---|
| 8 GB RAM or limited CPU | Standard, Performance, 2D. Close heavy applications. Try headless for boot tests. |
| 16 GB RAM, 4 or more modern cores | Standard Balanced, then Complete with KVM if available. |
| 32 GB RAM and fast SSD | Try Complete Quality. Run builds and long tests separately. |

These estimates are planning advice. No minimum host configuration was measured. Allow about 10 GB free beyond Ubuntu for an ordinary development tree and more for multiple copies and test captures. Use the Linux home filesystem for the project. Prefer a 1280 × 720 or larger workspace.

KVM lets QEMU use hardware acceleration when Linux can create a VM. Nested virtualization may be unavailable inside WSL. TCG emulates the guest in software. It works without KVM but does not remove WSL 2's own virtualization requirement.

## 3. Fresh installation on Windows

### 3.1 Prepare Windows and Ubuntu

1. Save work. In Task Manager → Performance → CPU check **Virtualization**. If disabled, use the PC maker's instructions to enter UEFI setup, enable Intel VT-x or AMD SVM and save. Ask the administrator on a managed PC. Leave unrelated firmware and security settings alone.
2. Open Start, type **PowerShell**, choose **Run as administrator** and run the install command below from any local folder. If WSL already works, list the installed distributions first and skip installation of an existing Ubuntu.
3. Restart Windows if requested. Open **Ubuntu 24.04** from Start. Wait for extraction. Choose a Linux username and password. Linux hides keystrokes during password entry. This password is for `sudo` in Ubuntu.
4. In PowerShell check the distribution and version. If Ubuntu is missing, use the online list and install the exact Ubuntu 24.04 name shown. A fresh WSL installation normally uses version 2. Back up an existing distribution before any conversion.

**Windows PowerShell · setup, one command at a time**

```powershell
wsl.exe --install -d Ubuntu-24.04
wsl.exe --update
wsl.exe -l -v
```

Look for `Ubuntu-24.04` and version `2`. For another registered name, substitute it throughout, including the INI. If needed, these PowerShell commands list choices, convert an existing version 1 installation and open the distribution respectively. Only run the conversion on version 1.

```powershell
wsl.exe --list --online
wsl.exe --set-version Ubuntu-24.04 2
wsl.exe -d Ubuntu-24.04
```

### Reading the commands

The Ubuntu prompt ends in a dollar sign for a regular user. Enter only the lines in the boxes. A trailing backslash continues the same Ubuntu command on the next line. Wait for each command to finish. Stop on an error. Use Chapter 13 before continuing. Never run the project as root.

See Microsoft's [WSL installation guide](https://learn.microsoft.com/en-us/windows/wsl/install) and [Linux GUI prerequisites](https://learn.microsoft.com/en-us/windows/wsl/tutorials/gui-apps) for host setup and updates.

<!-- page -->

### 3.2 Install packages and check the desktop

**Ubuntu · any directory**. Start a fresh Ubuntu terminal without inherited Make overrides. The first line refreshes the package list. The next installs the build, runtime and archive tools. Review the proposed changes and accept them. The last group adds sanitizer and isolated graphical test dependencies. Use Ubuntu's normal repositories.

```sh
sudo apt-get update
sudo apt-get install make clang lld llvm nasm mtools git less util-linux diffutils tar gzip \
  coreutils python3 python3-cryptography libargon2-1 ovmf \
  qemu-system-x86 qemu-system-gui libslirp0
sudo apt-get install libclang-rt-18-dev xvfb xauth openbox \
  xdotool libxfixes3 x11-xkb-utils xkb-data
```

If APT cannot find a package, check your connection, release and repository configuration. Resolve any failed update before retrying. For a runtime-only installation you can omit the last group.

```sh
uname -m
cat /etc/os-release
free -h
df -h "$HOME"
nproc
python3 --version
qemu-system-x86_64 --version
qemu-system-x86_64 -display help
ls /usr/share/OVMF/OVMF_{CODE,VARS}_4M.fd
test -S /tmp/.X11-unix/X0 && echo "X0 present"
ls -l /dev/kvm
id
```

Check for x86_64, Ubuntu 24.04, spare RAM and disk, available CPUs, Python 3.12, QEMU, GTK, both firmware files and X0 on WSLg. A missing KVM device permits TCG. Chapter 5 shows how to check the accelerator actually selected.

If the device exists, belongs to group `kvm` and your account lacks that group, an authorized administrator can run the following in your Ubuntu account. This grants access to hardware virtualization. Skip it if access is already available.

```sh
sudo usermod -aG kvm "$USER"
```

Save work and start a fresh login session. If necessary use a normal Windows restart when all work is safe. Recheck `id` and Diagnostics. Never open device permissions to everybody. If the device is absent, group membership alone cannot create it.

<!-- page -->

### 3.3 Obtain the verified package

1. With authorized access, open [MallOS on GitHub](https://github.com/arhamka/MallOS) → Releases → **v0.7.2-rc.1**. Download `MallOS-M7.2-RC-26bc536.zip`, not the automatic source ZIP. If access is denied, obtain the checked archive and digest from the owner. Never borrow an installed profile.
2. Save to Downloads. Open Windows PowerShell in Downloads using Explorer's address bar by typing `powershell` and pressing Enter. Check the archive before extraction.
3. For this specific prerelease the expected digest is the line below the command. Compare all 64 digits. A different version needs its own trusted digest.

```powershell
(Get-FileHash .\MallOS-M7.2-RC-26bc536.zip -Algorithm SHA256).Hash
```

```text
b0c90f9306dc11f4abd9ebd9e4608a5b80c66edda78bb553988cc9ebe2ff0d5b
```

4. Right-click the ZIP → **Extract All**. Choose a new folder named `MallOS-Kit` under Downloads. Open the directory containing `SHA256SUMS`, `MallOS.exe` and `MallOS-source.tar.gz`. Open PowerShell there. Run the following commands separately. The first command prints the EXE hash. Compare it with the digest below before continuing. The second opens Ubuntu in this Windows folder.

```powershell
(Get-FileHash .\MallOS.exe -Algorithm SHA256).Hash
wsl.exe -d Ubuntu-24.04
```

```text
98979607273d19ec4925f910716bc4cf3f0e21aee98a55e2f8f34f02537078eb
```

5. **Ubuntu · extracted kit**. Run these checks. Expect the kit path, the source archive and `OK` for every listed file. If the prompt starts elsewhere, use `cd "/mnt/c/Users/NAME/Downloads/MallOS-Kit"` in Ubuntu, replacing NAME and any redirected or nested folder with the actual path.

```sh
pwd
ls MallOS-source.tar.gz
sha256sum -c SHA256SUMS
```

> Stop on any mismatch. Download a fresh copy from the trusted source. Never generate a new manifest to make a damaged download pass.

<!-- page -->

### 3.4 Install the images and create your own accounts

**Ubuntu · extracted kit**. Only for an unused destination. This block checks the kit again, extracts the source under your Linux home, copies the boot images and creates two independent groups. The parentheses contain the directory changes. The block stops on an error. Do not continue with a partially extracted tree.

```sh
(
  set -eu
  umask 077
  sha256sum -c SHA256SUMS
  mkdir -p "$HOME/Projects"
  root="$HOME/Projects/MallOS"
  mkdir "$root"
  tar xzf MallOS-source.tar.gz --strip-components=1 -C "$root"
  mkdir "$root/build"
  cp server.img workstation.img "$root/build/"
  cd "$root"
  python3 scripts/launcher.py manifest
  make provision
  make provision-five
  python3 scripts/launcher.py diagnostics 3
  python3 scripts/launcher.py diagnostics 5
)
```

Expect two Stopped results with empty PID lists. The manifest records the trusted images locally. Provisioning creates keys and private handouts. First group boot creates the writable volumes. If the destination exists, stop. For an existing installation check status and backups. For a separate installation pick an unused short name and change every subsequent path, including the INI.

### 3.5 First sign-in

1. Open the EXE as in Chapter 4 **or** use the following Ubuntu lines. The terminal route builds missing prerequisites and can rebuild the images. Use the EXE for an unchanged prebuilt launch.
2. Wait for Core and three sign-in windows. In a second Ubuntu terminal change to the same project. Privately read `private/accounts.txt` as described in Chapter 7. Use the Security account on WS-02. Expect Overview → CCTV.
3. Log out. From the second terminal run `make stop` and check that all four guests close. For an EXE launch use **Stop group**.

```sh
cd ~/Projects/MallOS
make mall PROFILE=balanced
```

If the source rebuilt, verify it and refresh the manifest while stopped before using the EXE. Chapter 5 covers this step.


## 4. Run with MallOS.exe

### 4.1 Set the destination once

Keep the verified `MallOS.exe` and `MallOS.ini` beside one another in a trusted local Windows folder, such as the extracted kit. In Explorer enable file name extensions. Open the INI with Notepad, replace the template project path, then save as plain text under its original name. Avoid a hidden `.txt` ending.

```ini
Distro=Ubuntu-24.04
Project=~/Projects/MallOS
```

Use the exact installed distribution and the root containing Makefile. A leading `~/` expands to that Ubuntu user's home. An absolute path under `/home/` works. Use letters, digits, dashes, underscores, dots and slashes. Start Distro and Project at the left edge. Avoid spaces and traversal components. Never put a password here. The controller runs the specified project's code with your own rights.

![Windows launcher in the Stopped state](evidence/m72/idle.png)

*Figure 4A · Left, choose the size and mode. Right, check Live status. Below, verify your own path before launching. The captures use separate test paths.*

Double-click the EXE or enter `.\MallOS.exe` in Windows PowerShell in its folder. Leave Windows protections on. If blocked, verify the source and consult the administrator. The controller calls WSL, runs `scripts/launcher.py` and reads back the group state. It cannot install prerequisites or create accounts.

<!-- page -->

### 4.2 Start and observe

1. Even if Ubuntu is stopped, double-click the local copy. Wait while WSL starts and the controller reads the INI. `wsl.exe -l -v` in PowerShell should now show Running. **Stopped** in the controller refers to the selected MallOS group.
2. Choose **Standard** for Core and WS-02 through WS-04. **Complete** adds WS-05 and WS-06 and selects a different database. Complete and Balanced are initially selected. Switching the selection does not stop the previous group.
3. Select **Diagnostics**. Read available memory, CPU and accelerator information. Check the images and dependencies. Resolve any warning about missing media or scripts first.
4. Choose a mode while stopped. Select **Launch MallOS** once. Allow firmware and guest checks to finish. Expect Starting, then Running with IDs 1–4 or 1–6. Use the station windows for login. Core is ID 1.

![Standard Quality deployment running](evidence/m72/standard.png)

*Figure 4B · Standard in Quality. Check the IDs on the right. The dimmed Launch control and the profile lock prevent a second launch of that group.*

| Mode | When to choose it |
|---|---|
| Quality | Full motion resolution for fine visual inspection. |
| Balanced | Start here. The renderer can reduce moving resolution after slow frames. |
| Performance | Start with reduced motion and detail. Prefer this for TCG or a busy host. |

<!-- page -->

### 4.3 Replace one station or stop the group

![Complete Performance group running](evidence/m72/complete.png)

*Figure 4C · Complete in Performance. Use the Workstation selector and Restart on the right. Stop group is under the mode buttons.*

1. To replace a station, finish its edits and log out. Select its number, for example **WS-06**, then **Restart**. A running guest closes first. A closed guest simply starts. Check that the other windows remained open. Wait for secure login on the replacement.
2. To end the exercise, wait for pending commands to settle, log out and select **Stop group** for that size. Wait for Stopped. Check the other size if it was used. Closing Core also ends its whole group.
3. Closing only a workstation leaves Core and the others running. Closing only the controller leaves the entire group running. Reopen the same EXE and select the same size to reconnect.

### Find the project and its output

| Button | Destination or effect |
|---|---|
| Project folder | Requests Explorer at the configured Linux installation. |
| Documentation | Requests its `docs` folder. The historical kit predates this manual. |
| Logs | Requests `build/launcher`. Open the log matching the selected size. |
| Refresh | Reads status again. Normal polling runs every five seconds when idle. |

<!-- page -->

### 4.4 When the controller needs attention

![Check setup for a missing deployment script](evidence/m72/dependency.png)

*Figure 4D · The amber Check setup message points to a missing component. Read the detail line above the folder buttons.*

| What you see | What to do next |
|---|---|
| Check setup | Compare INI spelling, project root, Python, QEMU GTK, OVMF, X0 and the named script. Correct the cause, Refresh, then Diagnostics. |
| Starting or Busy | Wait. A lock may be held while the control socket starts. Check the correct group and its log. Never delete a lock. |
| Running with fewer IDs | Identify a closed workstation and restart only that number. |
| TCG | Software execution is available. Pick Performance on the next launch. |
| Stopped after a failed start | Check the last launch and guest logs. Investigate storage or image errors before retrying. |

**Rebuild** is for a trusted development tree. Stop both groups and back up the profiles. It runs `make -sj4 all` and updates the local image manifest. Inspect `build/launcher/build.log`, then Diagnostics. A rebuild may replace images. It cannot recover credentials or prove the source was trustworthy.

A failed automatic status read can retry once. Refresh before issuing another action. The controller does not automatically replay a launch, restart or stop.

## 5. Run from Ubuntu

### 5.1 Choose the source or installed route

For an installed kit, skip cloning and use `cd ~/Projects/MallOS`. For a fresh **source-only** installation, install Chapter 3 packages first. Run this in Ubuntu from your home. Git access requires an authorized account. Use the platform's sign-in flow and keep authentication material out of commands.

```sh
mkdir -p ~/Projects
cd ~/Projects
git clone --branch feature/final-release \
  https://github.com/arhamka/MallOS.git MallOS
cd MallOS
git status --short --branch
git rev-parse --short HEAD
```

Check the branch and revision before building. The remote branch may advance. To reproduce this particular candidate in a **fresh clean clone**, use `git switch --detach v0.7.2-rc.1` and verify `26bc536`. For branch work use Chapter 17. If Git says the destination exists, leave it intact. Use the existing tree or a new directory.

### 5.2 Build in the project root

From here on **Ubuntu** means Bash in `~/Projects/MallOS`, with the Chapter 3 tools, unless a different location is specified. Begin each new terminal with the first line. Check `pwd` and `ls Makefile`. Run maintenance only when both groups are stopped.

```sh
cd ~/Projects/MallOS
umask 077
make verify
make -j4 kernel
make -j4 all
python3 scripts/launcher.py manifest
```

Expect vendor checks marked OK, `build/mallos.elf` and then `build/initrd.tar`, `build/server.img` and `build/workstation.img`. The last line records both digests. A compiler failure needs the first error and the matching package or clean source. Never ignore a failed vendor check.

Expect a Stopped state from the manifest action when both groups are idle. On this new tree only, run `make provision` and `make provision-five` once, then `python3 scripts/launcher.py diagnostics 3` and `python3 scripts/launcher.py diagnostics 5`. For a locally compiled controller use `bash scripts/windows.sh` in WSL with the Windows Framework64 compiler, copy the pair from `build/windows` to a Windows folder and configure Chapter 4. A locally compiled EXE can have a different digest.

<!-- page -->

### 5.3 Choose one launch command

Use a graphical Ubuntu session for windows. **Terminal A** owns a foreground deployment. Leave it open. **Terminal B** in the same root sends controls. Use the matching profile, handout and stop command. To avoid a path inherited from an earlier demo, use a new shell or run `unset MALL_DIR FIVE_DIR WORKSTATIONS DEVICE` in both terminals before using defaults. The following are alternatives.

| Terminal A | Result and prerequisites |
|---|---|
| `make mall PROFILE=balanced` | Standard. Requires private. Look for Ready with 4 guests. |
| `make mall-five PROFILE=quality ACCEL=kvm` | Complete. Requires private-five and working KVM. Expect six guests. |
| `make mall-five PROFILE=performance ACCEL=tcg` | The same six with software execution. Expect a speed warning. |
| `make mall-headless` or `make mall-headless-five` | Same simulated field, no windows. Use for automated readiness or relay checks. |
| `make network` or `make network-five` | Station LAN without a simulator. No fresh field telemetry. |
| `make headless` or `make headless-five` | Station LAN only, without windows. |

`ACCEL=auto` probes KVM then falls back to TCG. Use any one of `PROFILE=quality`, `PROFILE=balanced` or `PROFILE=performance` on a group launch. A bad value stops startup. If KVM is denied, use auto or TCG. If the GUI fails, check GTK and X0. Keep the simulator terminal separate.

### 5.4 Standalone and legacy boots

On a disposable Standard profile already initialized by a full group, use `make standalone-core` to inspect Core alone or `make standalone-station` to start only WS-02. These share a profile lock and cannot form a pair. The isolated station has no reachable Core. Stop the single guest with Ctrl+C in terminal A or close its window. A first single-node boot on an empty set can leave an incomplete disk set for EXE diagnostics.

For an entirely separate no-network boot, `make run-server` or `make run-workstation` uses a legacy volume under `disks/` and prints serial output in the terminal. Close the QEMU window when done. These screens cannot demonstrate network login or the live mall.

<!-- page -->

### 5.5 Operate a running group

**Ubuntu · terminal B**. Look for the matching readiness line in A first. This Standard exercise uses a disposable installation. Sign in as Security and open CCTV, then run the first two controls separately, allowing each to appear. Log out and close WS-04 before the restart line.

```sh
cd ~/Projects/MallOS
make camera-loss MALL_DIR=private
make camera-restore MALL_DIR=private
make restart-workstation WS=4
python3 scripts/launcher.py status 3
make stop
```

Expect a simulation reply, a restored image, then Started workstation 4 and a new login. Status lists the live process IDs. A second start of a live node is refused. Stop waits for the launcher to release the profile. Check terminal A has exited.

For Complete, use the following instead. Close WS-06 before the restart. If the station still exists, wait for its exit message. Simulator targets always use `MALL_DIR`, even for Complete.

```sh
make camera-loss MALL_DIR=private-five
make camera-restore MALL_DIR=private-five
make restart-workstation-five WS=6
python3 scripts/launcher.py status 5
make stop-five
```

### 5.6 Find logs

```sh
tail -n 30 build/launcher/private-five.log
tail -n 30 build/auto/live-server-1.log
tail -n 30 build/auto/live-workstation-2.log
```

The first path belongs to Complete EXE or bridge launches. Use `private.log` for Standard. Direct Make launches print to A. The LAN runner copies serial logs on node exit. Replace `auto` with `kvm` or `tcg` if you set ACCEL explicitly. Expect Core listening or MallShell secure on successful grouped boots. A missing file before exit can be normal. For the boot tests use `tail -n 30 build/server.log` and `tail -n 30 build/workstation.log` instead. Save logs before another run reuses the names.

<!-- page -->

### 5.7 Check the build

**Ubuntu · disposable source root**. Stop both groups. Run just one suite at a time. Tests write to build and may replace boot images or evidence. The basic regression, full driver and endurance exercise are separate choices.

```sh
make -j4 images
make test ACCEL=tcg
make regression ACCEL=tcg
make scheduler-lab ACCEL=tcg
make reproducible
```

| Step | Expected evidence and recovery |
|---|---|
| images and test | Helper images, then PASS for server, workstation, invalid role and probe. Check `build/server.log` and related logs if boot fails. |
| regression | Base suites through graphical content checks. On failure read the first failing suite and rerun its individual target after correcting the cause. |
| scheduler-lab | FCFS, round-robin and MLFQ guest trials. Compare turnaround, waiting, first response and switches under the same accelerator. |
| reproducible | Current ELF, initrd and two images match two independent builds. On mismatch compare source and toolchain with `ENVIRONMENT.md`. |

### 5.8 Full verification and reliability

Install the graphical test tools first. Use disposable, stopped groups for the issued-profile checks. Keep Python assertions on and use an uninterrupted session. Substitute `kvm` for `tcg` on an accelerated host. The following are independent commands.

```sh
ACCEL=tcg bash scripts/verify_m7.sh
ACCEL=tcg python3 scripts/reliability.py --rehearsal
ACCEL=tcg python3 scripts/reliability.py
```

The full driver records `build/m7-final-tcg/progress.txt` and individual logs. The rehearsal checks instrumentation. Only the last command runs a continuous hour with five users, fresh media, extended test sessions and audit replay. Keep the printed JSONL file. A timeout or failed assertion is a failed run. Check display tools, host load and storage before starting a new run.

> `make clean` deletes **everything under build**, including local logs, packages and any nested installations. Use only in a throwaway tree after checking and copying anything wanted. Rebuild with `make -j4 images` and refresh the manifest. See Chapter 17 for safer maintenance.


## 6. Work in VS Code

### 6.1 Open the right workspace

1. Install VS Code on Windows with its PATH option and add Microsoft's WSL extension. In Ubuntu run `cd ~/Projects/MallOS` and `code .`. The dot opens this folder. Allow the first connection to install the VS Code Server. See [VS Code in WSL](https://code.visualstudio.com/docs/remote/wsl).
2. Verify the lower-left remote indicator names your Ubuntu distribution. Explorer should show Makefile and `.vscode` directly at the top. Trust only a verified copy. If already in the editor, use **WSL: Reopen Folder in WSL** from the command palette.
3. Select Terminal → New Terminal. In the integrated terminal run `pwd`, then `ls Makefile`. If a drive letter appears, reopen in WSL. Build and provision new groups as in Chapter 5. No editor task issues credentials.
4. Use Terminal → Run Task or the command palette's **Tasks: Run Task**. Every name below has the prefix **MallOS ·**. Run a single launch task. Read its terminal until Ready appears.

| Task suffix | Exact process or dependency |
|---|---|
| Build images | `make -j4 all` |
| Build MallOS | First Build images, then `python3 scripts/launcher.py manifest`. Default build via Ctrl+Shift+B. |
| Launch standard | `make mall PROFILE=balanced` |
| Launch complete | `make mall-five PROFILE=balanced` |
| Launch balanced | `make mall-five PROFILE=balanced` |
| Launch performance | `make mall-five PROFILE=performance` |
| Launch quality | `make mall-five PROFILE=quality` |
| Stop standard | `make stop` |
| Stop complete | `make stop-five` |
| Regression tests | `make regression` |
| Diagnostics | `python3 scripts/launcher.py diagnostics 5` |

Use the matching Stop task and wait for the launch terminal to exit. If a foreground relay remains, focus its terminal and press Ctrl+C once. Use **Tasks: Terminate Task** for a remaining idle task only after checking the group is stopped.

<!-- page -->

### 6.2 Debug the host controller

Install Python and Python Debugger in the WSL extension host. Select the Ubuntu interpreter that has cryptography, normally `/usr/bin/python3`. Open Run and Debug. The three configurations below use debugpy, the workspace root, the integrated terminal, `ACCEL=auto` and **MallOS · Build images** before launch.

| Configuration after MallOS · | Workstations | Directory | PROFILE |
|---|---|---|---|
| 4 VMs · Balanced | 3 | private | balanced |
| 6 VMs · Balanced | 5 | private-five | balanced |
| 6 VMs · Performance | 5 | private-five | performance |

Equivalent Ubuntu invocations for the first and third configurations follow. For the second, change performance to balanced in the second invocation.

```sh
ACCEL=auto PROFILE=balanced python3 scripts/network.py \
  --mall --workstations 3 --directory private
ACCEL=auto PROFILE=performance python3 scripts/network.py \
  --mall --workstations 5 --directory private-five
```

1. On a disposable group, click the margin beside the start of `run` in `scripts/network.py`. Select one configuration and press F5. Inspect `args.directory` and `args.workstations`. Press F5 again to continue. Remove the breakpoint before a live demonstration.
2. This debugger follows the Python relay. Pausing it during service interrupts traffic and can expire sessions. For the guest, use the Core console and the serial evidence from Chapter 5. Do not inspect or share private handouts in the debugger.
3. Resume execution, run the matching stop task and wait. Open the saved serial files under `build/auto`. Search for `Core listening`, `MallShell secure` or the first storage error.
4. To develop, save a clean baseline, edit a source file and press Ctrl+S. Run Build MallOS while stopped, then `make test` in the integrated terminal. Run the relevant module suite and Regression tests before keeping a change. If a build fails, select the first diagnostic, fix it and rebuild.

The project verification exercised task processes and debug arguments outside the editor. Menu placement and actual editor gestures may vary by version.

## 7. Accounts and login

### 7.1 Use the handout for this group

A new issuance generates an independent development authority, server and station identities, account verifiers and a private handout. A login selects the role. A station number never assigns one. Do not reuse real passwords.

| Group | First issuance only | Private handout |
|---|---|---|
| Standard | `make provision` | `private/accounts.txt` |
| Complete | `make provision-five` | `private-five/accounts.txt` |

**Ubuntu · root, off camera**. Use `less private/accounts.txt` or `less private-five/accounts.txt`. Each row gives a name and password. Press q to exit and close that private terminal. If less is unavailable, open the file privately in a local editor without saving. Never paste its contents into a chat, screenshot or bug report.

![Graphite workstation at secure sign-in](evidence/m72/login.png)

*Figure 7A · Check TLS verified and the Core connection above the form. The eye control temporarily shows typed text.*

1. On any connected station, select Username. For a practice example, use `security` and substitute the corresponding local value for `<private password>`. Never type the angle brackets.
2. Press Tab, type the password with a US keyboard layout, then Enter or **Log in**. Escape clears the form. Wait for the dashboard. The enabled default names appear on the next page. The separate `disabled` test identity cannot sign in.
3. Choose **Log out** at the top right. Confirm that the form returns before handing over a station. Separate operators can sign in simultaneously.

<!-- page -->

### 7.2 Understand the access boundary

Everyone has Overview, Floor map, Shops and scoped Reports. Core checks access on each request. The following scopes apply to the initial roles. An administrator may have reassigned a name since issuance.

| Initial name and role | Work permitted | Important limits |
|---|---|---|
| `admin` · Administrator | Monitor and control devices, export stills, handle incidents, edit shops, manage enrollment and review audit. | No tenant stock. Cannot change current identity here. |
| `manager` · Mall Manager | View cameras, doors, power and lighting. Handle cases, edit listings, announce and see station availability. | No export, door or light changes, stock or access administration. |
| `security` · Security Operator | View and export CCTV, command staff doors and PA, handle authorized cases. | No energy, lighting, administration or stock. |
| `facilities` · Facilities Operator | Read power, control lights and rules, view PA, limited door status and relevant incidents. | No CCTV, door or PA commands, incident changes or stock. |
| `tenant` · Tenant | Browse shops, edit own contact, manage assigned stock and view its movements. | No common device layers, other stock or tenant meters. |

### 7.3 Read sign-in messages

- **Incorrect username or password**. Check the correct handout, lowercase name and layout. After a third failure a persistent 30-second lockout applies. Wait before retrying. A disabled identity requires an administrator.
- **Workstation revoked or not enrolled**. Check Administration → Workstations from another enrolled station. Only pre-issued identities can be enabled. Development certificates expire after 90 days. Check host time and obtain authorized replacement planning if expired.
- **Session expired. Log in again.** Normal limits are five idle or thirty total guest minutes. A heartbeat alone does not renew activity. Reboot, a new TLS connection, account changes and revocation can end access.
- **Access denied** or **State changed. Review and retry.** Confirm the role, scope and latest record. Chapter 9 covers account changes. Chapter 17 covers passwords. Reissuing a deployment is never a password reset.

## 8. The Graphite interface

### 8.1 Find your way around

![Administrator Overview with operations tiles](evidence/m72/m6-dashboard-admin.png)

*Figure 8A · Administrator. Start with the connection and station in the top bar, then read the tiles and Recent events. Device availability is on the right.*

- **Left rail**. Select Overview, Floor map, CCTV, Doors, Incidents, Shops, Energy, Lighting, PA zones, Inventory, Reports or Administration where your role permits. The menu icon collapses labels. Hover over an icon to see its name. Click the menu again to restore labels.
- **Top bar**. Check site, TLS, station, Core time, bell, gear, identity and Log out. If the link is delayed, treat the screen as cached. Wait for current data before acting.
- **Dashboard**. Click a tile to open its module. The last five visible events are a short activity feed. Use Reports or the administrative audit for earlier records.
- **Lists**. Click a row, then read the right pane. Search by name, `#10` or `Unit 1` where applicable. A partial match can find several objects. Verify the exact ID in details. Inventory searches name or SKU.
- **Filters**. Click a value repeatedly to cycle. Floor selection resets zone. To clear a narrow search, remove its text, cycle back to All and check the page. Previous and Next move between results.

<!-- page -->

### 8.2 Compare management and security

![Manager operations view](evidence/m72/m6-dashboard-manager.png)

*Figure 8B · Mall Manager. Select Current demand to investigate a change or Reports for station availability. The management view omits access administration.*

![Security workspace](evidence/m72/m6-dashboard-security.png)

*Figure 8C · Security Operator. Compare CCTV, open doors, PA and cases. The Map tile takes the place of power monitoring. Fewer visible devices can reflect access scope.*

<!-- page -->

### 8.3 Compare facilities and retail

![Facilities dashboard with lighting rules](evidence/m72/m6-dashboard-facilities.png)

*Figure 8D · Facilities. Select Lighting rules to inspect enabled schedules. Ordinary doors counts controllers. It does not grant lock control.*

![Tenant dashboard with unit and stock](evidence/m72/m6-dashboard-tenant.png)

*Figure 8E · Tenant. Check the unit first. Low stock and Empty lead to Inventory. Floor map locates the assigned shop. Recent events are scoped to the unit.*

<!-- page -->

### 8.4 Notifications and display preferences

![Notification drawer with a camera case](evidence/m72/m6-notifications.png)

*Figure 8F · Open the bell and choose a visible case or All incidents. Without an eligible case, check recent activity. The badge is not an acknowledgement.*

![Settings in the workstation](evidence/m72/m6-settings.png)

*Figure 8G · Open the gear or your identity. Toggle Compact sidebar, Reduce motion, Performance mode, Open map in 3D or Start in orthographic view. Quiet notification badge reduces animation while retaining the indicator. Choose Save workstation preferences.*

<!-- page -->

### 8.5 Change appearance and use the controls

![Midnight appearance on the login form](evidence/m72/midnight.png)

*Figure 8H · Toggle Theme in Settings to change Graphite to Midnight. Save, log out and check the palette. Repeat to return to Graphite.*

Saved display choices belong to this workstation disk. They can affect the next operator on that station. The splash, Core and Windows controller stay Graphite. There is no in-guest resolution picker. Use GTK window size or fullscreen for the 1280 × 720 logical workspace. Fractional scaling can soften text.

| Action | How |
|---|---|
| Point and activate | Aim the guest arrow tip. Press and release on the same enabled control. Drag a slider to change a draft. |
| Work without a mouse | Tab or Shift+Tab moves focus. Up or Down traverses actions. Enter or Space activates. Left and Right adjust a focused slider. |
| Correct text | Click to position, drag to select, type to replace, or use Left, Right and Backspace. Use printable ASCII. |
| Scroll | Wheel or Page Up and Page Down on eligible lists. The stock movement pane has its own paging. |
| Cancel | Escape dismisses an open menu, drawer, editor, enlarged view or confirmation first. On the main view it signs out. |
| Host shortcuts | Ctrl+Alt+F toggles GTK fullscreen. With PS/2, click to grab, then Ctrl+Alt+G to release or recapture. |

<!-- page -->

### 8.6 Read the Core Server

![Core Server diagnostics with four panels](evidence/m72/hd-core.png)

*Figure 8I · The local Core console. Read from left to right for access, field state, automation and kernel health. Counts change during startup and replay.*

Core opens its diagnostics automatically. It needs no workstation login for this local view. Keep physical access to the host controlled.

1. **Access and events**. Check secure peers and active users separately. A connected login form is not an authenticated user. Watch counts when someone signs in or closes a station.
2. **Field network**. Check device availability, faults and commands. Allow several reporting cycles after launch. A station-only network has no running field generator.
3. **Automation and data**. Compare service activity, storage and journal counters. An exhausted journal or a failed flush needs operator attention. Stop before attempting recovery.
4. **Kernel and network**. Check free pages, heap, tasks, run queues and sockets. Early isolation checks deliberately exercise faults. Compare changes with serial logs before diagnosing a crash.

Closing this window ends service to every station in this deployment. To leave the display without stopping Core, switch windows or minimize it.


## 9. Mall operations

### A · Find a failed camera and export a still

**Administrator, Manager or Security** can view. Only Administrator and Security can export. Use a running simulated mall. The examples use Standard in terminal B. For Complete add `MALL_DIR=private-five` to each simulator command.

![Four synthetic camera tiles](evidence/m72/operations/m5-grid.png)

*Figure 9A · CCTV → Camera grid. Each tile shows its own name, status and timestamp. The colored patterns are generated inside the simulation.*

1. Open **CCTV**. Clear filters. Search for `Camera 01`. Select it and verify **#10** in details. The camera name and numeric control ID are different.
2. Clear the search to compare cameras. Choose **Camera grid**, then Previous or Next. Click a tile to return to a single preview or choose **List**. Use **Enlarge**, then **Return**.
3. With #10 selected, run `make camera-loss`. Wait for **Signal lost** and the blanked preview. Select **Cases** when an incident is linked. Use **Show on map** to locate it. Run `make camera-restore` and wait for a current picture.
4. Return to CCTV, select the healthy feed and choose **Export → Confirm**. Check the result and have an administrator verify the audit entry. If disabled, check permission, selected frame, freshness and pending requests.

Core keeps only the latest synthetic still at `/data/frame.ppm` on its private guest volume. A later export replaces it. There is no Windows download, live surveillance or video archive.

<!-- page -->

### B · Operate an ordinary staff door

**Administrator or Security** may command. Manager observes. Facilities has limited visibility. No function here applies to emergency exits.

![A closed and unlocked simulated staff door](evidence/m72/operations/m5-doors.png)

*Figure 9B · In Doors, read the physical position and lock state separately. The right pane also shows last report, request number and outcome.*

1. Select **Doors → B1 Parking** using the floor filter. Choose **Staff door 02**, ID **#11**. Wait for a fresh, closed state. **Open** describes position. **Unlocked** describes the lock.
2. Select **Lock** if unlocked or **Unlock** if locked. Review the device, then choose **Cancel** once. Verify no change. Repeat and select **Confirm**.
3. Watch the request number. **Pending** means wait. **Confirmed** should agree with the new report. For **Failed** or **Unknown**, check the latest state and history before taking any further action. Restore the original lock state with the opposite confirmed command.
4. In terminal B run `make door-forced`. Watch **Forced open** and the linked incident. Commands are disabled while open. Choose **Case history**, acknowledge the case and run `make door-normal`. Resolve it using the next page.
5. Check **Reports → Door activity**. An administrator can also inspect **Administration → Audit log**. The field simulator and the operator action produce different records.

<!-- page -->

### C · Follow an incident from opening to resolution

**Administrator and Manager** handle authorized incidents. **Security** handles security cases. **Facilities** reads eligible cases. The system opens cases from faults. There is no free-text ticket creation screen.

![Open incident for a staff door](evidence/m72/operations/m5-incident.png)

*Figure 9C · Compare severity, cause, stage, creation time and latest change. The button acknowledges the selected case.*

1. For a fresh exercise run `make door-held` on a normal #11. Open the bell and select the case, or choose **Incidents**. From a device history, choose **All incidents** to remove the single-device restriction.
2. Click **All statuses** to cycle through Open, Acknowledged and Resolved. Cycle **All severities** to Warning or Critical. A held door is a warning. A forced door is critical. Use the correct floor and zone or clear both.
3. Select the row. Note the incident number and device. Choose **Acknowledge → Confirm**. Look for Acknowledged and the operator ID on another authorized screen.
4. Choose **Show on map** if needed. Run `make door-normal`. Return to the same record. Wait for fresh telemetry and **Condition cleared**. Choose **Resolve → Confirm**.
5. Filter by Resolved. Check the closer and last change. Use **Reports → Incident history** for recent transitions. If the record disappears under Open, change the filter before assuming it was lost.

Acknowledging a case leaves the fault in place. Resolving requires both acknowledgement and a cleared, fresh condition. Clearing a fault does not erase its history.

<!-- page -->

### D · Read energy use and investigate a peak

**Administrator, Manager or Facilities**. The eight meters cover Crosswalk and South corridor on each of four floors.

![Energy view showing a selected area and stored history](evidence/m72/operations/m6-history.png)

*Figure 9D · The top row separates present power, stored energy, sampled peak and count online. The chart follows the selected area.*

1. Choose **Energy**. Start with All floors and All zones. Cycle the floor to **B1 Parking**, then the zone to **Crosswalk**. Select **Meter 116**. The selection gives meter details and map navigation. Set the area filters to narrow the totals.
2. Compare **Now** in kW with accumulated **kWh**. Cycle Last minute, Last 10 min and Last hour. Switch between Line chart and Bar chart. Allow time for ten-second storage intervals to appear.
3. Run `make energy-warning`, then `make energy-peak` after the warning appears. The demonstration loads are 9.4 kW and 16.5 kW. Compare the nominal 8.5 kW warning and 12 kW abnormal thresholds. Open **Incidents** or **Show on map**.
4. Run `make energy-normal`. Check live demand returns to a varying value. A historical peak can remain. A manager or administrator can close the case after recovery.
5. Try `make meter-offline`, wait for the online count to fall, then run `make meter-online`. No signal, partial coverage and gaps are missing observations. Never enter zero to fill them.

There are no tenant meters. Gaps over two seconds and source resets break integration. The newest unflushed interval can be lost. This view cannot be used for invoices.

<!-- page -->

### E · Set brightness and automate a zone

**Facilities or Administrator** may change lights. Manager observes.

![Lighting draft set to 42 percent](evidence/m72/operations/m6-brightness.png)

*Figure 9E · The slider sets a draft. Compare it with the reported level on the left after the command completes.*

1. Select **Lighting → Lights 117** on B1. Record its level and any rule before editing. Drag the slider to 42 or focus it and use Left and Right. Choose **Apply level → Confirm**. Wait for the reported level.
2. Choose **Off** or **On** for 0 or 100%. The 25, 50 and 75% buttons are also presets. Each requires **Apply level → Confirm**. Restore the desired level. A manual command can put an existing rule on hold.
3. Select **Schedule**. Set distinct UTC times as six digits, for example `080000` and `210000`, a brightness from 1 to 100, and at least one day. Toggle **Enabled**. Select **Review schedule → Confirm**. Check the next event.
4. For a short test on an unused zone choose **Demo window** in Schedule and confirm immediately. Expect the on event about 20 seconds from setup and off about 15 seconds later. Inspect **Reports → Schedule execution**.
5. Reopen Schedule to change the same weekly rule or toggle to **Disabled**, review and confirm. To release a manual hold use **Resume → Confirm**. Saving a rule also releases the hold.

One rule per zone. Missed events are skipped. A disabled rule does not itself request Off. Check the actual reported level separately.

<!-- page -->

### F · Send a silent PA announcement

**Manager, Security or Administrator** can issue a command. Facilities may view the current state. Only the eight simulated public-address zones are available.

![PA zones with template and progress](evidence/m72/operations/m6-pa.png)

*Figure 9F · Choose the zone on the left. Check connection and current activity before reviewing the template on the right.*

1. Choose **PA zones**. Cycle floor and zone to B1 Parking and Crosswalk. Select **PA 118**. Wait for a fresh, idle speaker.
2. Use **Prev** and **Next** to read the five approved messages. They cover welcome, closing in 30 minutes, customer service, the seasonal market and the food court.
3. Choose **Review announcement**. Verify the destination and text. Cancel if the wrong template is selected. Otherwise select **Confirm** once.
4. Compare the request outcome with playback on another authorized station. Expect simulated progress after roughly two seconds and idle again at about five seconds. The host produces no audio.
5. In **Reports**, cycle the report name to **Announcement history**. Select the same area, device and time range. Compare the request and completion. For a linked fault select **Open case** if present.

One confirmation targets one zone. Busy or unavailable devices cannot accept another playback. There is no microphone, text-to-speech, free-form broadcast or emergency override. For a timeout, review the history and current state before considering another command.

<!-- page -->

### G · Find a shop and update the directory

All five roles can browse. **Administrator and Manager** maintain public listings. A **Tenant** can change only the contact for the assigned shop.

![Tenant viewing the public directory](evidence/m72/operations/m6-directory.png)

*Figure 9G · Select the row, verify the unit and floor, then use Show on map. A tenant sees an Inventory shortcut for the assigned shop.*

1. Choose **Shops**. Set the floor to Ground, category to Fashion and search for `Linen Bay`. Select Unit 1. Use **Show on map** and check the highlighted location. Return to Shops.
2. Clear the search and cycle **All categories** through Fashion, Home, Gifts, Technology and Dining. Use Previous and Next. A restrictive zone can hide a valid result.
3. As Manager or Administrator choose **Manage listing**. Note the old values. Enter a fictional public contact of 1–39 characters, for example `Desk 17`. Set local opening and closing minutes measured from midnight. Use `600` for 10 am and `1260` for 9 pm. Closing must be later, within the same day.
4. Select the desired Open or Closed status. Choose **Review changes → Confirm**. Check the revised listing from another station. Restore practice values when finished.
5. As Tenant select your assigned row and **Edit my contact**. Review and confirm. Operating hours and status remain under management control. Check that another shop offers no private inventory access.

<!-- page -->

### G continued · Create a product and record a movement

**Tenant only**. Use a disposable shop. New and archived products consume lifetime capacity.

![Private inventory with movement pane](evidence/m72/operations/m6-inventory.png)

*Figure 9H · Check the shop name and unit at the top. The table shows SKU, price in PKR, quantity, minimum and state. Movements are timestamped in UTC.*

1. Choose **Inventory → Add product**. Use an unused SKU such as `LAB-17`, name `Canvas bag`, price `25000` paisa (PKR 250), threshold `3`, opening quantity `5` and a category. Choose **Review changes → Confirm**. Search the SKU and verify quantity 5.
2. Select **Edit** to revise the name, price, threshold or category. Review and confirm. Use **Adjust stock**, not the product editor, for a quantity change.
3. Select **Adjust stock → Remove**, enter `2`, review **5 to 3**, then confirm. Check Low stock and the movement. Cycle Active products to Low stock or Empty and check **Reports → Low and empty**.
4. Select the item, choose **Adjust stock → Add**, enter `2`, review and confirm. Clear the filter to see the recovered row. Page through **Older** and **Newer** or scroll over Movements. Compare **Reports → Stock movements**.

Use 1–15 uppercase letters, digits or hyphens for SKU, a 1–31 character name, 1–99,999,999 paisa and 0–1,000,000 units or threshold. Adjustments must be positive and stay in range. **Archive at zero stock** requires confirmation and is permanent. Archived rows still count toward 64 lifetime slots per shop.

<!-- page -->

### H · Choose the right report

![Operational records and summary chart](evidence/m72/operations/m6-operations.png)

*Figure 9I · Reports opens on an authorized category. Read the active range and filters before comparing workstations.*

1. Choose **Reports**. Click the first selector repeatedly until the desired name appears. The list skips unauthorized reports. Recheck the filters after changing type.
2. **Current** is a snapshot. For history choose Last minute, Last 10 min or Last hour. Where available, cycle floor, zone and device. For Incident history choose a severity. Page through records or switch the energy chart style.
3. Compare a recent event with its source screen. For no rows, widen the time and area. Missing samples and filtered results cannot establish that nothing happened.

| Readers | Reports and what they show |
|---|---|
| All non-tenants, within scope | Operations for recent changes, Device availability for current health, Incident history for transitions, Announcement history for PA. |
| Administrator, Manager and Security | CCTV availability and Door activity for signal status and door events. |
| Administrator, Manager and Facilities | Energy and peak, Lighting activity and Schedule execution for consumption, changes and rule outcomes. |
| Administrator and Manager | Station availability for connection history. |
| Assigned Tenant | Inventory summary and Low and empty for current stock, Stock movements for recent changes. |

The windows draw on at most 256 recent operational transitions, 64 movements per unit and 360 ten-second energy intervals. Busy periods can shorten coverage. No CSV export is implemented.

<!-- page -->

### H continued · Administer access and inspect audit history

**Administrator only**. First take the offline backup in Chapter 17. Use a disposable group and keep a different enrolled station available. A management dashboard does not grant these permissions.

#### Change an existing account

1. Open **Administration → Accounts**. Use Previous and Next, select a different account and check its ID, role, last sign-in and access. Note the original values.
2. Choose **Manage access**. Toggle Enabled or Disabled. To reassign, cycle the role and, for Tenant, enter a valid shop unit from 1 to 30. Never assign a shop merely to inspect its inventory.
3. Re-enter your own administrator password privately. Choose **Confirm access change**. This submits directly. Check the row and audit result. The affected user may be signed out. A disabled account cannot return.
4. For a practice reversal, restore the original role, unit and enabled state using the same process. The next login loads the current grants. The current identity is protected. You cannot create arbitrary permission sets.

#### Revoke or restore a workstation

1. Open **Administration → Workstations**. Select a different station by ID and check presence and last heartbeat. Record the original setting.
2. Choose **Manage access**, set Disabled, re-enter your administrator password and select **Confirm access change**. Core drops the revoked connection. The window may keep retrying.
3. Select the same issued station, restore Enabled and confirm with your password. Wait for a secure connection or restart only that station. Sign in again. Only existing pinned identities qualify. This does not generate keys.

#### Inspect audit and registry

- Select **Administration → Audit log → Latest**. Note the sequence, actor, source, operation and result. Use **Older** or **Newer**. Compare a confirmed operation with its recorded result. The audit is append-only. Administrators cannot erase an entry here.
- Choose **Device registry on map**. Switch to 2D if needed. Select an eligible simulated marker. Review **Suspend device → Confirm** and check its state. Reverse with **Resume device → Confirm**. An active case, pending operation or stale link can block this action. Administrative suspension differs from a simulated cable outage.


## 10. Interactive 3D digital twin

### 10.1 Start with the plan

Every signed-in role can use **Floor map**. The drawing represents the same fictional mall in two views. Changing the camera never issues a device command.

![B1 Parking in the two-dimensional plan](evidence/m72/twin/2d.png)

*Figure 10A · Floor tabs are at the top. Select a space to inspect its contents. The controls below move around a zoomed plan.*

1. Choose **Floor map**. If a saved preference opens 3D, click **2D floor plan**. Choose B1 Parking, Ground, First or Second. B1 has no retail units.
2. Search for a place by name or ID. Click **All layers** repeatedly to narrow results. Choose **Zoom +** and use Left, Right, Up or Down to pan. Choose **Fit** to see the floor again.
3. Click a zone. Choose from its contents using **More items** or **First items** where shown. Click a shop or marker, read its ID and choose **Open details**. On the destination screen **Show on map** returns to the location.
4. Return to Floor map, clear the search and select **3D digital twin**. A previously selected item can remain highlighted. Recheck the floor and layer after switching.

Use the plan when overlapping geometry obscures a room or when a slower host makes rotation uncomfortable. Both views depend on the same Core permissions.

<!-- page -->

### 10.2 Move around the whole building

![The assembled Tideway Arcade building](evidence/m72/twin/building.png)

*Figure 10B · Select All for the whole building. The right pane summarizes the selection or building. The lower toolbar changes the camera and floor spacing.*

| Desired movement | Gesture or control |
|---|---|
| Rotate and tilt | Left-drag horizontally to orbit and vertically to tilt. A four-pixel movement becomes a drag. Release before picking an object. |
| Pan | Right-drag or middle-drag to move the scene across the viewport. |
| Zoom | Wheel over the model. Use the minus and plus camera icons as an alternative. |
| Move in steps | Hover or focus the eight icons for zoom out, zoom in, rotate 30 degrees, tilt and four pan directions. |
| Tour | Select Orbit 360. Use Stop orbit or take control by dragging. |
| Compare shapes | Toggle Perspective and Ortho. Orthographic view removes distance scaling. |
| Recover the view | Reset refits the view and restores perspective. Choose All to leave a single floor. Clear search and layer filters separately. |

Quality draws at native resolution. Balanced can lower resolution while moving. Performance can use 363 × 205 during motion and simplify decoration. Stationary rendering returns to the native 726 × 410 viewport. The visual model is schematic. Do not take engineering measurements from it.

<!-- page -->

### 10.3 Separate floors and pick a shop

![Exploded four-floor model](evidence/m72/twin/exploded.png)

*Figure 10C · Select All → Explode. Use Gap + or Gap - to separate or bring floors closer. Use Assemble to close the gaps. These controls require the whole building.*

![Isolated Ground floor](evidence/m72/twin/ground.png)

*Figure 10D · Choose Ground or select a floor and use Isolate floor. Select Shops, type Linen Bay and choose Next match. Check Unit 1 and use Open details. Clear the search before switching to devices.*

<!-- page -->

### 10.4 Read layers and open live objects

![Ground floor map with layer menu](evidence/m72/twin/layers.png)

*Figure 10E · Click the layer name to cycle or its arrow for the authorized list. Use Tab, Up or Down and Enter. Escape or an outside click dismisses the list.*

| Layer | Try this |
|---|---|
| All layers and Shops | Click a visible surface. A nearer object can hide the one behind it. Next match steps through eligible matches even if obscured. |
| Cameras | On Ground find Camera 14, ID 41. Click the blue marker to see its authorized synthetic preview. Open details leads to CCTV. |
| Doors | Choose a lilac marker and read position, lock and link in Doors. The marker alone cannot unlock anything. |
| Energy | Choose Meter 122 on Ground. Mint means normal, amber warning, red abnormal and grey unavailable. |
| Lighting | Inspect Lights 123. Dark indicates off, gold shows reported brightness and grey means unavailable. |
| PA | Pick the pink marker for the active floor. Open details to check the zone. |
| Open incidents | Look for amber warnings or red critical signals. Choose View incident or Critical incident when offered. Acknowledged but unresolved cases can remain. |

Administrator and Manager can inspect the full operational layer set. Security lacks energy and lighting. Facilities lacks cameras. A tenant sees All layers and Shops with only authorized data. If a marker is missing, check role, floor, search and layer before suspecting the connection.

## 11. Device simulation

### 11.1 Address the right group

Use only a disposable simulated mall. Launch `make mall` or `make mall-five` in Ubuntu terminal A and wait for Ready. Open terminal B in the same root. Each column below is a separate alternative. Each cell is **one command**. Type wrapped arguments on the same line, including MALL_DIR. Wait for the visible effect and restore the same ID before trying another fault.

A `Simulation` reply confirms the controller accepted the input. Wait for the next device report and Core update before judging the GUI. An explicit `DEVICE=` takes the numeric plan ID, not the trailing digits of a camera or door name. Default values in these tables assume no inherited Make overrides.

| Standard | Complete | Effect and recovery |
|---|---|---|
| `make camera-loss` | `make camera-loss MALL_DIR=private-five` | #10 stays connected but reports Signal lost. |
| `make camera-restore` | `make camera-restore MALL_DIR=private-five` | Return #10 to a normal picture. |
| `make device-offline DEVICE=10` | `make device-offline DEVICE=10 MALL_DIR=private-five` | Pause camera reports. Watch Stale then Offline. |
| `make device-online DEVICE=10` | `make device-online DEVICE=10 MALL_DIR=private-five` | Resume reports. Clear any separate signal loss too. |
| `make device-offline` | `make device-offline MALL_DIR=private-five` | Pause default door #11. Any compatible endpoint ID works. |
| `make device-online` | `make device-online MALL_DIR=private-five` | Resume door reports. Verify fresh time and health. |

Camera changes reach Administrator, Manager and Security. For a Ground demonstration substitute `DEVICE=41` on both camera commands. Door availability is also visible to Facilities within scope. Tenants cannot subscribe to the field.

With the default one-second interval, allow more than two and six guest seconds for late and offline detection respectively. Wall time can differ. Online restores reporting. Normal clears a mode. Neither erases an incident.

<!-- page -->

### 11.2 Doors and common-area meters

| Standard | Complete | Effect and observer |
|---|---|---|
| `make door-forced` | `make door-forced MALL_DIR=private-five` | #11 opens forcibly. Security sees Critical. |
| `make door-held` | `make door-held MALL_DIR=private-five` | #11 reports Held open. Look for Warning. |
| `make door-normal` | `make door-normal MALL_DIR=private-five` | Close the leaf and clear the forced, held, fail or timeout mode. Check lock separately. |
| `make door-fail` | `make door-fail MALL_DIR=private-five` | Reject an attempted Lock or Unlock. Look for Failed. |
| `make door-timeout` | `make door-timeout MALL_DIR=private-five` | Ignore a request. Wait for Unknown. Restore with door-normal. |
| `make energy-warning` | `make energy-warning MALL_DIR=private-five` | #116 reports 9.4 kW. Check High load. |
| `make energy-peak` | `make energy-peak MALL_DIR=private-five` | #116 reports 16.5 kW. Check Abnormal load. |
| `make energy-normal` | `make energy-normal MALL_DIR=private-five` | Return to varying demand. |
| `make meter-offline` | `make meter-offline MALL_DIR=private-five` | Pause #116. Look for missing readings. |
| `make meter-online` | `make meter-online MALL_DIR=private-five` | Resume #116. Earlier gaps remain. |

Start failure experiments with the door closed and reachable. Set the mode **before** an authorized confirmation. Wait for the result, clear the mode and check history. A mode alone does not create a command. For a second attempt, first use door-normal and wait for healthy reports.

Meter data reaches Administrator, Manager and Facilities. For Ground use `make energy-peak DEVICE=122 MALL_DIR=private-five` and `make energy-normal DEVICE=122 MALL_DIR=private-five` on Complete. On Standard omit the directory argument.

<!-- page -->

### 11.3 Lighting, PA and a complete field outage

| Standard | Complete | Effect |
|---|---|---|
| `make light-offline` | `make light-offline MALL_DIR=private-five` | Pause light #117. |
| `make light-online` | `make light-online MALL_DIR=private-five` | Resume its reports. |
| `make light-fail` | `make light-fail MALL_DIR=private-five` | Reject a confirmed level change. |
| `make light-timeout` | `make light-timeout MALL_DIR=private-five` | Ignore a change. Verify outcome before retry. |
| `make light-normal` | `make light-normal MALL_DIR=private-five` | Clear the mode. Check level and manual hold. |
| `make pa-offline` | `make pa-offline MALL_DIR=private-five` | Pause PA #118. |
| `make pa-online` | `make pa-online MALL_DIR=private-five` | Restore reports. |
| `make pa-fail` | `make pa-fail MALL_DIR=private-five` | Reject a confirmed template. |
| `make pa-timeout` | `make pa-timeout MALL_DIR=private-five` | Ignore a request. Inspect history. |
| `make pa-normal` | `make pa-normal MALL_DIR=private-five` | Clear the mode. Check Idle. |
| `make stop-simulators` | `make stop-simulators MALL_DIR=private-five` | Disconnect the field. Core and stations continue. |
| `make simulators` | `make simulators MALL_DIR=private-five` | Restart generators. Wait for fresh reports. |

Lighting reaches Administrator, Manager and Facilities. All non-tenants see PA within their role. Meter, light and PA IDs start at 116, 117 and 118. Add three per area up to 137, 138 and 139. Invalid combinations are rejected. The simulator library's invalid, duplicate, backwards and reset meter inputs are internal test cases, without public Make controls.

> A field outage can generate many persistent incidents. Use a throwaway group. Restoring generators leaves the journal intact. Check all affected commands and cases before continuing.

## 12. Multiple workstations

### Run a coordinated handover

1. In Ubuntu terminal A launch `make mall-five PROFILE=balanced`. Wait for all six guests. Keep a second terminal at the same root. Use the Complete handout privately. If a machine is slow, use Performance at the next launch.
2. Sign in separately on WS-02 as Administrator, WS-03 as Manager, WS-04 as Security, WS-05 as Facilities and WS-06 as Tenant. On Core compare secure peers and sessions. Allow each authentication to complete.
3. On WS-03 and WS-04 open CCTV and choose Camera 01. On WS-02 open Incidents. Keep Energy on WS-05 and Inventory on WS-06. In B run `make camera-loss MALL_DIR=private-five`. The first three should see the event in their permitted views. The last two should receive no camera detail.
4. Acknowledge on WS-04. Check WS-02 for the new stage. Restore in B with `make camera-restore MALL_DIR=private-five` and wait for fresh frames. Resolve on WS-04. Confirm the same case number and resolution on WS-03.
5. Log out on WS-06 and close that window only. Look for presence loss on Core. Watch CCTV continue elsewhere. In B run `make restart-workstation-five WS=6`. Wait for secure login and sign in again. Verify the same assigned unit and saved records.
6. Log out of all workstations. Run `make stop-five` in B. Confirm A returns and `python3 scripts/launcher.py status 5` shows Stopped.

### Understand a link interruption

**Diagram 2 · What happens to a signed-in operator**

```text
Current view  ->  delayed probe  ->  cached view, writes blocked
                                      |
                     same session + fresh probe + sync -> resume
                     lost TLS or expired session       -> log in
                     revoked enrollment                -> admin
```

A station normally sends heartbeats every two guest seconds. After four seconds without one Core marks it stale. After twelve it can be offline and lose the session. These station thresholds differ from device freshness. A brief delay can recover on the same connection. A replacement VM keeps its identity and disk but never its token. Verify outcomes after recovery. Never resend an interrupted command blindly.


## 13. Troubleshooting by symptom

### 13.1 Installation, editor and launcher

Use Windows PowerShell for WSL commands and Ubuntu in the project root for other commands. Stop at the first failed check. A failed boot is a reason to preserve logs before another attempt.

| Symptom | Likely cause and check | Safe action and verification |
|---|---|---|
| Ubuntu missing | `wsl.exe -l -v` has no Ubuntu 24.04. | Install with Chapter 3. Launch from Start and verify version 2. |
| WSL will not start | Virtualization off or WSL outdated. Check Task Manager and `wsl.exe --status`. | Enable virtualization through approved setup, update WSL, restart Windows after saving work. Open Ubuntu and run `uname -m`. |
| No GTK window | Missing GUI backend or WSLg. Check display help and X0 in Chapter 3. | Install qemu-system-gui or update WSL. Reopen Ubuntu. Expect GTK in the list and Diagnostics to pass. |
| VS Code connection fails | Wrong remote, extension or blocked server download. Check WSL indicator and Output → WSL. | Open the distribution first. Install the WSL extension, allow the approved download and run `code .`. Verify `pwd`. |
| KVM denied | Check `ls -l /dev/kvm` and `id`. The device may be hidden. | Use the group procedure only for a permission issue. Otherwise use TCG. Check mode in status and boot output. |
| Tool missing | Read the first command not found or linker error. Check `command -v clang` or the named tool. | Install its Chapter 3 package. Verify version, then repeat the failed command. |
| Wrong project | Compare `pwd` and `ls Makefile scripts/launcher.py` with the INI. | Change to the Linux root, correct INI and Refresh. Verify the displayed project. |
| No rule to make target | Check spelling, branch and Makefile. A source snapshot may be older. | Match Chapter 15 exactly. Use `make -n mall` to preview the recipe without starting the group. |
| Check setup or Checking persists | Wrong INI, unavailable WSL or slow response. Check `wsl.exe -l -v` and launcher status. | Wait for host activity to settle. Fix the named issue, refresh once and verify Stopped or Running before acting. |

<!-- page -->

### 13.2 Startup and interaction

| Symptom | Likely cause and check | Safe action and verification |
|---|---|---|
| Image missing | `ls build/*.img` lacks server or workstation. | Stop both sizes. Restore the verified pair or run `make -j4 all` from trusted source. Refresh the manifest, then Diagnostics. |
| Image checksum fails | Changed build or corrupt copy. Compare the kit manifest and installed hashes using Chapter 17. | Restore trusted images or reproduce a known build before recording any new manifest. Repeat both diagnostics. |
| Already running or Busy | Profile lock held. Check status 3 and 5 and the launcher log. | Reattach to the same size. Wait or use its matching stop. Verify empty PIDs. Never remove sockets manually. |
| Login refused | Wrong group, keyboard, locked or disabled account. Compare station and handout privately. | Wait out lockout, check access from another administrator station. Expect the correct role on Overview. |
| Core Server timeout | Wrong boot mode, Core still starting or a stalled host. Check terminal A, peer count and guest logs. | Use a grouped launch. Reduce host load and allow automatic retry. Verify TLS and current data. |
| Station disconnected | Window closed, link lost, expired certificate or enrollment revoked. Check IDs, time and Administration. | Wait for retry, restore authorized enrollment or reopen only a closed station. Verify a fresh secure login. |
| Pointer offset | Host scaling or captured relative mouse. Compare guest tip with hover state. | Return to normal scaling or toggle fullscreen. After stop try `make mall POINTER=ps2`. Verify a harmless sidebar click. |
| Keyboard captured or wrong text | VM focus, capture or non-US layout. Test the username field off camera. | Release with Ctrl+Alt+G in GTK, focus the station and check US input. Tab to verify focus. |
| Simulator unavailable | Wrong directory, plain network launch or stopped generator. Check A and `ls -l private/.field` for Standard. | Use a mall launch and its correct MALL_DIR. If paused, run simulators for that directory. Verify fresh device timestamps. |

<!-- page -->

### 13.3 Performance, storage and recovery

| Symptom | Likely cause and check | Safe action and verification |
|---|---|---|
| Six VMs lag | TCG or CPU pressure. Check accelerator, `nproc` and host Task Manager. | End other heavy work. Stop cleanly, choose Performance or Standard. Check responsiveness and secure peers. |
| 3D moves slowly | Software drawing or scaling. Check a stationary view and the current profile. | Stop orbit, reduce motion, use Performance or 2D. Verify a selection and its details. |
| Memory pressure | Several groups, builds or apps. Check `free -h` and both status results. | Stop unused groups normally. Close heavy apps. Recheck available memory and boot the smaller group. |
| VirtIO block timeout or storage failure | A flush may have exceeded its deadline. Inspect Core serial output, `df -h .` and `cat /proc/pressure/io` if present. | Stop, preserve the entire failed copy and logs, reduce I/O and retry on a separate copy on healthy storage. Require clean replay, Core listening and secure stations. |
| Missing disk or incomplete issuance | A file was removed or belongs to another generation. Compare the stopped directory with its backup. | Restore the complete matching set into an unused installation. Verify identity, old history and diagnostics. |
| Pending account update | Maintenance was interrupted. Check for `.pending-accounts` in the group. | Keep staging intact. Resume the same authorized update with identical input. Check status and login. |
| Corrupt temporary build | Interrupted build, stale image or stress settings. Compare source and vendor checks. | Use a fresh source tree. Run `make verify`, `make -j4 images` and `make reproducible`. Check both image hashes. |

### When to stop retrying

During a six-guest test, Core replayed existing records and then logged `VirtIO block timeout lba=0 type=4`. Repeating immediately failed again. A later run after I/O pressure fell succeeded with the same disks. This observation does not establish the cause of every timeout.

If replay is rejected, the audit volume is full, or failures recur on healthy storage, keep the failed copy offline. Preserve the original and last backup separately. Use Chapter 17 and involve the maintainer. Never turn off flushes, bypass verification, prune records or overwrite more recent history.

## 14. Live demonstrations

### A · Five minutes to resolve a camera incident

**Before the audience arrives**. Prepare a fresh Standard group with Chapter 3 or 5, two Ubuntu terminals in the project, and the Standard handout off screen. Check display, free space and clock. In A run the following and wait for four guests. Start the clock after login. Use WS-02 Security and WS-03 Manager. Leave WS-04 at login.

```sh
make mall PROFILE=balanced
```

| Time | Operator action | Audience should see |
|---|---|---|
| 0–1 min | Show Core, then both Overview screens. Select CCTV on WS-02 and Incidents on WS-03. | One Core, three secure stations and different views of one site. |
| 1–2 min | Security selects Camera 01, #10. Use Enlarge, then Return. In B run `make camera-loss MALL_DIR=private`. | The synthetic feed disappears and a case opens. |
| 2–3 min | Manager opens the case and selects Acknowledge → Confirm. On Security use Cases and Show on map. | The same ID and acknowledgement are visible to both. |
| 3–4 min | Run `make camera-restore MALL_DIR=private` in B. Reopen the case on Manager, wait for Condition cleared, then Resolve → Confirm. | The picture returns. The Resolved filter retains the case. |
| 4–5 min | Compare Reports → Incident history. Log out and use `make stop` in B. | A complete sequence and all four windows closing. |

**Fallback**. If the camera was already faulty, restore it first and close the previous case. If the simulator cannot start, use the labelled figures in Chapters 9 and 10, identify them as earlier captures and stop any active group. Check `python3 scripts/launcher.py status 3` for Stopped.

<!-- page -->

### B · Ten minutes across three departments

**Prepare**. Use a disposable Standard group. Before presenting, check the three station windows, Standard credentials, idle lighting rules and a clear door #11. Use A for launch and B for controls in the same root. Sign in as Security on WS-02, Facilities on WS-03 and Administrator on WS-04. Refresh expired sessions privately.

```sh
make mall PROFILE=performance ACCEL=auto
```

| Time | Operator action | Watch for |
|---|---|---|
| 0–2 min | Administrator → Floor map → 3D digital twin → All → Explode. Drag, isolate Ground, select Linen Bay. | The same shop and ID in 2D and 3D. |
| 2–4 min | Security → Doors → Staff door 02. In B run `make door-forced MALL_DIR=private`. Open Case history, acknowledge and confirm. | Door position, the critical case and disabled controls while open. |
| 4–5 min | In B run `make door-normal MALL_DIR=private`. Wait for fresh closed state and resolve the case. | Administrator sees the history. |
| 5–7 min | Facilities → Energy → B1 Parking → Crosswalk. Run `make energy-peak MALL_DIR=private`, then `make energy-normal MALL_DIR=private`. | Demand rises and falls. Administrator can acknowledge and resolve the cleared case. |
| 7–9 min | Facilities → Lighting → Lights 117. Note the old level, apply 42%, confirm and restore the old level. Administrator → Reports → Lighting activity. | The reported level and transition record agree. |
| 9–10 min | Administrator → Administration → Audit log → Latest. Log out. In B run `make stop`. | Recent audit numbers and a clean return to A. |

**Fallback**. Use the 2D plan if rotation lags. If a station closes, wait for its exit, then reopen it with its number, for example `make restart-workstation WS=3`. If a command times out, show history instead of resending. Verify Stopped using `python3 scripts/launcher.py status 3`.

<!-- page -->

### C · Twenty minutes with all five roles

**Prepare**. Use a fresh Complete group. Check both terminals point to the same installation. Reserve time for five private sign-ins and an extra boot. Check current host load, handout and free space. In A run the command below. Assign WS-02 through WS-06 in order to Administrator, Manager, Security, Facilities and Tenant.

```sh
make mall-five PROFILE=balanced
```

| Time | Sequence and terminal B commands | Evidence |
|---|---|---|
| 0–3 min | Show Core, compare all five rails and open Settings on Tenant. | Five secure sessions and a restricted shop view. |
| 3–6 min | Manager → Floor map → 3D → All → Orbit 360, Stop orbit, Explode, Ground → Cameras. Choose #41. | Camera 14 on Ground. Tenant has no camera layer. |
| 6–9 min | Run `make camera-loss DEVICE=41 MALL_DIR=private-five`. Security acknowledges in Incidents. Run `make camera-restore DEVICE=41 MALL_DIR=private-five`, then resolve after clear. | Camera, case and authorized views agree. |
| 9–12 min | Facilities → Lighting → Lights 117 → Schedule. Set 60%, Demo window, Review schedule, Confirm. Watch both edges, then disable and confirm. | Two UTC events and a Schedule execution report. |
| 12–14 min | Manager → PA zones → PA 118 → Next → Review announcement → Confirm. | Silent progress, then Announcement history. |
| 14–17 min | Tenant → Inventory. Follow the LAB-17 example in Chapter 9. Compare Low and empty and Stock movements. | A shortage, recovery and no Manager stock view. |
| 17–19 min | Log out and close WS-06. Run `make restart-workstation-five WS=6`. Sign in privately again. | Peers continue. The recorded quantity survives. |
| 19–20 min | Read the latest audit as Administrator. Log out, run `make stop-five` then `python3 scripts/launcher.py status 5`. | All six guests close and PIDs are empty. |

If idle expiry occurs, log back in. If Complete is too slow, stop it and use the ten-minute Standard route. Rotate roles after logout for the retail example using Standard credentials. Do not claim simultaneous five-role operation in that fallback.


## 15. Master command reference

### 15.1 Installation, building and maintenance

The Makefile has 100 named phony targets. They describe actions and include the internal FORCE dependency. Each Make entry is a literal Ubuntu command from the project root. File rules produce intermediate artifacts. `make -n TARGET` previews a named recipe after replacing TARGET. Use a disposable checkout for all tests. Chapter 3 covers host installation, Chapter 5 shows expected boot output and Chapter 13 covers errors.

| Command | Purpose, result and cautions |
|---|---|
| `make verify` | Read and check vendor manifests. Stop on any mismatch. |
| `make kernel` | Compile and link the freestanding kernel only. |
| `make all` | Default for plain `make`. Build server and workstation images. `-j4` allows four build jobs. |
| `make images` | Also build probe, invalid, check, nettest, iptest, socktest, lantest, lantest-client, cryptotest and tlstest images. |
| `make reproducible` | Compare current artifacts with two independent builds. Requires temporary space. |
| `make FORCE` | Internal phony dependency for the scheduler duration check. No standalone work. |
| `make clean` | Destructive. Deletes the entire build tree. Use only on a stopped, verified disposable copy. |

**File targets**. Use `make build/mallos.elf` for the kernel or `make build/initrd.tar` for the user payload. `make build/server.img`, `make build/workstation.img` and `make build/check.img` build specific images. The general `build/%.img` rule accepts recognized boot roles. For scheduler images see scheduler-lab. Object and dependency files are managed automatically.

### Provisioning changes private state

| Command | Scope |
|---|---|
| `make provision` | Create private once. WORKSTATIONS defaults to 3. Keep that value for the controller. |
| `make provision-five` | Create private-five once. FIVE_DIR can change the destination of a separate test set. |
| `make update-accounts` | Replace five development passwords on both stopped groups using the protected input. See Chapter 17. |

<!-- page -->

### 15.2 Launch, stop and restart

All launch targets can write guest data. Standard group launches require private and Complete requires private-five. Use `ACCEL=auto`, `ACCEL=kvm` or `ACCEL=tcg`. Select a rendering profile as in Chapter 5. GTK uses `POINTER=absolute` by default. Use `POINTER=ps2` for relative capture.

| Command | Scope and result |
|---|---|
| `make run` | Alias of run-server. |
| `make run-server` | No-NIC legacy server, terminal serial output. |
| `make run-workstation` | No-NIC legacy workstation, no Core login. |
| `make standalone-core` | Only provisioned node 1 from private. |
| `make standalone-station` | Only provisioned node 2 from private. |
| `make network` | GTK station LAN, WORKSTATIONS defaults to 3. |
| `make headless` | Same network without windows. |
| `make network-five` | GTK station LAN with five workstations. |
| `make headless-five` | Same six guests without windows. |
| `make mall` | Standard GTK with simulator. |
| `make mall-five` | Complete GTK with simulator. |
| `make mall-headless` | Standard simulation without windows. |
| `make mall-headless-five` | Complete simulation without windows. |
| `make restart-workstation WS=2` | Restart closed Standard station 2–4. |
| `make restart-workstation-five WS=6` | Restart closed Complete station 2–6. |
| `make stop` | End Standard, including its field if present. |
| `make stop-five` | End Complete and release its profile lock. |

For custom paths, use `MALL_DIR` on Standard group launch, restart and stop. Use `FIVE_DIR` on Complete equivalents. Use the same directory at every step. Only the default paths are supported by the Windows bridge. Use short paths to stay within Linux socket name limits. Mall sizes are fixed. Changing a station count does not issue more identities.

<!-- page -->

### 15.3 Simulation and bridge commands

**Ubuntu · terminal B, project root**. All 26 simulator targets are state-changing. The full side-by-side invocations and their restoration procedures are in Chapter 11. Prefix each name below with `make`. Append `MALL_DIR=private-five` for Complete. For example, `make light-normal DEVICE=123 MALL_DIR=private-five` restores the Ground light's command mode.

| Scope | Trigger and recovery targets |
|---|---|
| Generator | `stop-simulators` disconnects it. `simulators` starts it. |
| Camera | `camera-loss` removes signal. `camera-restore` restores it. |
| Reachability | `device-offline` pauses reports. `device-online` resumes them. |
| Door | `door-forced` and `door-held` set open faults. `door-fail` rejects and `door-timeout` ignores commands. `door-normal` clears. |
| Meter | `energy-warning`, `energy-peak` and `energy-normal` choose load. `meter-offline` and `meter-online` change reporting. |
| Light | `light-offline` and `light-online` change reporting. `light-fail` rejects, `light-timeout` ignores and `light-normal` clears the mode. |
| PA | `pa-offline` and `pa-online` change reporting. `pa-fail` rejects, `pa-timeout` ignores and `pa-normal` clears the mode. |

`make mall INTERVAL=0.5` selects a half-second period at launch. Valid values run from 0.25 through 1 second. The default is 1. Use `python3 scripts/scenario.py --help` to list the direct actions. The underlying local form `python3 scripts/scenario.py private loss 10` has the matching restore `python3 scripts/scenario.py private restore 10`. Use only with the isolated running simulator.

**Windows bridge in Ubuntu**. Prefix each row with `python3 scripts/launcher.py`. The count is workstations, 3 or 5. The default is 5. Read the returned JSON. On error inspect the message before proceeding.

| Arguments | Result |
|---|---|
| `status 3` or `diagnostics 5` | State only or validation plus recent output. |
| `start 5 balanced` | Start Complete in the background using WSLg. |
| `restart 5 balanced 6` | Replace WS-06 even if live. Existing group mode remains. |
| `stop 5` | Stop Complete. Wait for Stopped. |
| `manifest` or `rebuild` | Write local hashes or build and write hashes. Stop both sizes first. |

<!-- page -->

### 15.4 Boot, persistence and network tests

**Test copies only**. These targets build their prerequisites. For VM tests add `ACCEL=tcg` or `ACCEL=kvm`. Check exit status and the final PASS lines. Some tests deliberately cause faults or terminate test VMs. On failure, retain logs, check the named guest and repeat only after diagnosis.

| Command | Behavior checked |
|---|---|
| `make test` | Normal roles, invalid selection, probe, serial checks and framebuffer input. |
| `make stress` | Extended 12,000-tick scheduler boot tests. Rebuild normal images afterward. |
| `make recovery` | Interrupted transaction, replay and corrupt state handling. |
| `make negative` | Damaged boot payload and failed sector read on disposable copies. |
| `make storage` | MallFS v2 migration, capacity, unaligned writes, corruption and power cuts. |
| `make database` | Core database initialization, integrity and replay. |
| `make persistence` | Storage, recovery and database suites together. |
| `make ethernet` | Guest Ethernet delivery on the isolated LAN. |
| `make transport` | ARP, ICMP, UDP, TCP retransmission and close. |
| `make sockets` | User-space socket interface and cleanup. |
| `make cluster` | Four independent machines and concurrent station streams. |
| `make networking` | Ethernet, transport, sockets and cluster group. |
| `make crypto` | Guest cryptographic implementation checks. |
| `make tls` | Encrypted peer connections and identity checks. |
| `make protocol` | Sanitized host parser tests plus the valid protected exchange. |

After stress use `make -j4 images`, verify ordinary image hashes and run `python3 scripts/launcher.py manifest` while stopped. The special test role images are for the harness. Never substitute one for an operator boot image.

<!-- page -->

### 15.5 Accounts, deployment and field tests

Install the full Chapter 3 packages including private X11 tools and the matching Clang sanitizer runtime. Use a dedicated tree. Do not set Python optimization flags, which disable assertions.

| Command | Behavior checked |
|---|---|
| `make core` | Concurrent secure clients, HELLO, pre-login denials and heartbeat. |
| `make auth` | Valid and invalid login, lockout, disabled account, token and logout. |
| `make roles` | Role-scoped grants and denial. |
| `make registry` | Account changes, revocation, re-enabling and persistence. |
| `make sessions` | Session limits and cleanup. |
| `make presence` | Heartbeat and online, stale and offline states. |
| `make events` | Authorized subscriptions and updates. |
| `make audit` | Journal behavior, access and capacity boundaries. |
| `make security` | Crypto, protocol, TLS, authentication, roles, sessions, registry and audit. |
| `make account-test` | Disposable development-account tests. May read the configured DEMO_ACCOUNTS file. |
| `make launch-test` | Headless multi-guest launch, identities, locking, stop and reboot. |
| `make gui` | Workstation sign-in and native graphical behavior. |
| `make pointer-test` | GTK pointer and capture behavior on a private display. |
| `make regression` | Base boot, storage, negative, network, security, Core, presence, events, launch and GUI suites. |
| `make domain-test` | Original plan validation, identifiers and replay. |
| `make gateway-test` | Field messages, faults, timeouts and reconnection. |
| `make isolation-test` | Separation of workstation and device paths. |
| `make operations-test` | Authorization and simulated operation changes. |

A base regression does not run the whole mall, renderer and endurance sequence. Use Chapter 5 for the independent drivers. Never run them concurrently in one tree.

<!-- page -->

### 15.6 Integration, graphics and benchmarking

| Command | Behavior checked |
|---|---|
| `make m5-gui` | Camera, door, incident and mapping interactions. |
| `make m5-sync` | Scoped event synchronization and recovery. |
| `make mall-launch-test` | Simulated deployments, scenario controls and cleanup. |
| `make m5-integration` | Domain, isolation, gateway, operations, synchronization, GUI and mall launch in order. |
| `make lifecycle-test` | Workstation closure, relaunch and surviving peers. |
| `make report-test` | Host report calculations under sanitizers. |
| `make m6-services` | Report math, areas, energy, controls, directory, inventory and activity. |
| `make m6-gui` | Energy, controls, inventory, reports, layers and dashboards. |
| `make m6-sync` | Extended scoped synchronization with the larger catalog. |
| `make m6-mixed` | Simultaneous commands, frames and private stock. |
| `make profile-test` | Stopped profile snapshots or test issuance, GTK role logins and group isolation. Allow space for ten guests. |
| `make m6-integration` | Lifecycle, services, GUI, extended sync, mixed and profile tests. |
| `make raster-test` | Host renderer calculations under sanitizers. |
| `make scheduler-lab` | Nine independent boots, three policies and three workload types. |

For `make scheduler-lab ACCEL=tcg` inspect `build/tcg/scheduler/results.md`, `trials.json` and `mixed.svg`. The KVM equivalent writes under build/kvm. These are guest-tick comparisons for a controlled workload.

### Additional test and debug entry points

Use `make -j4 images` first. On a prepared test host use `ACCEL=tcg python3 scripts/twin_test.py` for picking and layers, `ACCEL=tcg python3 scripts/orbit_test.py` for orbit performance and `ACCEL=tcg python3 scripts/launchtest.py --gtk` for graphical deployment. They need private display tools. For controller debugging use Chapter 6. For real WSLg window checks use `DISPLAY=:0 GDK_BACKEND=x11 python3 scripts/gtk_display.py` with an available desktop.

<!-- page -->

### 15.7 Other host commands and packaging

These are developer operations. Work in a clean disposable Git checkout with Chapter 3 tools and sufficient space. The extracted kit lacks Git history. Build images before local packaging. Do not point any output at a preserved release.

| Ubuntu command from source root | Prerequisites and result |
|---|---|
| `bash scripts/windows.sh` | Windows interop and the Framework64 compiler. Writes the unsigned EXE under build/windows and preserves an existing output INI. |
| `python3 scripts/release.py` | Clean tracked files and current build. Creates a local source and image set in build/release and checks its hashes. |
| `python3 scripts/release.py --submission` | Also needs the approved report, presentation, video and recording index. Writes build/submission. |
| `python3 scripts/portable.py` | Requires a clean tree, the submission inputs, verified Windows pair, test digest record and template INI. Builds a new local candidate ZIP and sidecar. |
| `python3 scripts/portable.py --check build/MallOS-M7.2-RC-26bc536.zip` | For that specific archive use a matching 26bc536 checkout with corresponding builds, EXE, template and sidecar. The verifier compares HEAD. |
| `python3 scripts/portable.py --check build/MallOS-M7.2-RC-26bc536.zip --boot` | Also starts both sizes on WSLg with new temporary identities. Allow time for clean builds. |

Do not use an assembly command just to inspect a download. A revision mismatch needs the matching source, not a changed digest. These local operations do not upload anything. See `docs/RELEASE.md` and `docs/PUBLICATION.md` before any distribution decision.

### Where to find the remaining command families

- **Windows and installation** · Chapters 2–4 give PowerShell, APT, firmware and extraction commands. Never enter those commands into the guest login form.
- **Testing and debugging** · Chapters 5–6 give the full driver, reliability, WSL workspace and Python invocations. Chapter 13 gives status and resource checks.
- **Private maintenance** · Chapter 17 covers backups, Git checkpoints, credential changes and recovery. Those operations need a stopped deployment and an approved operator.


## 16. Project directory guide

### What belongs where

```text
MallOS/
  Makefile                build rules and public commands
  README.md               overview and entry points
  ENVIRONMENT.md          tools and tested versions
  .vscode/                tasks.json and launch.json
  .github/workflows/      continuous integration
  assets/                 font atlas, license, station artwork
  boot/                   limine.conf
  kernel/
    arch/x86_64/          startup, CPU, APIC and linker script
    drivers/              block, network, display, serial, input
    include/              kernel interfaces and ABI
    port/                 freestanding headers and lwIP settings
  user/
    core.c  db.c          server and persistent database
    auth.c  events.c      access and subscriptions
    gateway.c             simulated field dispatch
    proto.c  wire.c       MallProto messages
    tls.c  secure.c       secure connections and primitives
    shell.c  center.c     sign-in and operational screens
    ui.c  graphics.c      native controls and drawing
    twin.h  raster.c      interactive model and rendering
  vendor/                 Limine, lwIP and crypto dependencies
  scripts/                builders, supervision, tests, simulator
  tests/                  C checks for protocol, reports, raster
  windows/                MallOS.cs, MallOS.ini and Smoke.cs
  docs/                   guides, architecture and evidence
  build/                  generated output and diagnostic logs
  disks/                  legacy no-network writable media
  private/                Standard deployment, local only
  private-five/           Complete deployment, local only
```

The bottom four directories appear as needed. The source archive may omit Git metadata. Use `scripts/provision.py` for the issuance implementation, `network.py` for guest lifecycle and `launcher.py` for the Windows bridge. In scripts, `mall.py` defines locations, `segment.py` isolates the field, `simulator.py` models devices and `scenario.py` handles controls. The Python tests and `verify_m7.sh` live alongside them.

<!-- page -->

### Diagram 3 · From source files to a running mall

```text
verified vendor files + kernel C + x86-64 assembly
                    | Clang, NASM and LLD
                    v
             build/mallos.elf
                    |
guest programs + runtime + libraries + assets
                    | link guest executables, pack with initrd.py
                    v
             build/initrd.tar
                    |
      both outputs + EFI loader + boot configuration
                    | scripts/image.py and mtools
           +--------+-------------------+
           v                            v
    build/server.img           build/workstation.img
           |                            |
       QEMU + OVMF                  QEMU + OVMF
           |                            |
       Core + 1.raw            station + its own .raw
```

1. Vendor checks protect the supplied inputs against accidental changes. Compilation uses a freestanding target. The resulting binaries are meant for the guest.
2. User programs and shared runtime components are linked separately from the kernel. The initial RAM archive supplies them at boot. Make assembles firmware-readable images without mounting a host disk.
3. QEMU boots both roles from read-only media with separate firmware variables. A workstation can share the same boot image as its peers while retaining a distinct identity and writable disk.
4. Inside each local group, `ca.pem` is a secret signing key, `ca.der` its certificate, `accounts.bin` the bootstrap verifiers and `accounts.txt` the handout. Numbered `.node` bundles pair with numbered `.raw` volumes. Keep all of them together.
5. The launcher uses transient `.stations`, `.field` and `.stop` files. Never copy a live deployment. Diagnostic output goes under `build/launcher` and the applicable accelerator directory. Build outputs and logs can be replaced on a later run.

For deeper reference open `docs/ARCHITECTURE.md`, `docs/NETWORK.md`, `docs/SECURITY.md`, `docs/DATABASE.md` and `docs/RENDERER.md` in the matching source tree.

## 17. Backup, recovery and maintenance

### 17.1 Stop and preserve a complete group

1. Wait for pending changes, check the latest outcome and record the audit sequence privately. Save any source edits. Log out and use the matching Stop group button or Make target.
2. In Ubuntu at the root, run `python3 scripts/launcher.py status 3` and `python3 scripts/launcher.py status 5`. Expect Stopped with empty PIDs for both. Resolve any pending account publication before routine backup.
3. Run the block below for a provisioned Standard group. It uses a new owner-only folder outside Git and holds a nonblocking lock for the copy. For Complete change the first assignment to `profile=private-five`. Record each printed location privately.

```sh
(
  set -eu
  umask 077
  profile=private
  backup=$(mktemp -d "$HOME/mallos-backup.XXXXXXXX")
  test ! -e "$profile/.pending-accounts"
  flock -n "$profile" cp -a --sparse=always "$profile" "$backup/"
  diff -qr "$profile" "$backup/$profile"
  printf 'Verified copy in %s\n' "$backup"
)
```

Expect the final location with no differences. If the lock fails, check for another operator. If a copy differs, leave the original alone and create a new verified copy after resolving the cause. Store an additional protected offline copy. A second folder on the same computer cannot protect against loss of that computer.

### Restore into a new location

Use a separate installation of the matching source and images. Follow the Chapter 3 setup block only through the manifest line, then close the block with `)`. Skip provisioning. Keep both the original and backup stopped. From that unused project root copy the whole saved group, substituting the recorded backup path for BACKUP. The destination must not already exist.

```sh
test ! -e private && test ! -L private &&
  cp -a --sparse=always BACKUP/private ./ &&
  diff -qr BACKUP/private private &&
  python3 scripts/launcher.py diagnostics 3
```

For Complete substitute private-five throughout and count 5. Stop if the copy or comparison fails. Boot only the working copy. Verify the previous audit entry, station identities, enrollment and stock. Keep older binaries away from upgraded data.

<!-- page -->

### 17.2 Protect credentials and check integrity

The simplest practice is random issuance on a fresh installation. Do not edit the handout expecting it to change an existing login. Never share a certificate bundle, deployment archive or private password file.

For an authorized development password change on **both** stopped groups, keep the Chapter 17 backup, existing handouts, active administrator and enrolled WS-02. Allow temporary space for a Core disk copy per initialized group.

1. In a private editor create `.demo-accounts` under the project root with owner-only access. Include exactly one row each for admin, manager, security, facilities and tenant. Use one space between the name and its new 1–63 character printable ASCII password without whitespace. Do not enter passwords on a command line.
2. Use `chmod 600 .demo-accounts` then `make update-accounts`. This uses authenticated maintenance for initialized groups. Check each result. If interrupted, preserve staging and rerun with the same input. Do not discard `.pending-accounts`.
3. Confirm sign-in separately with each revised handout. A retained `.demo-accounts` also affects future provisioning. Keep it protected and outside Git. For one-profile maintenance see `docs/NETWORK.md`.

### Compare boot images

**Ubuntu · installed project**. Check the local record and print the current hashes. The launcher manifest must already exist.

```sh
sha256sum -c build/launcher-images.sha256
sha256sum build/server.img build/workstation.img
```

For revision 26bc536 compare these values in server, workstation order.

```text
d3b2792a007f685987b6b2b03d673122cccc6cdd6a5bc9b0bb9245adf2e1fb1e
cac61b0532b8f869f6374c699da7c1459747f6f465ffe792a8c0c6b532bfe0e2
```

A local manifest alone cannot prove origin. Compare with a separately verified package. For damaged output rebuild in a clean matching source tree using `make -j4 all` and `make reproducible`. Only then run `python3 scripts/launcher.py manifest`. Repeat Diagnostics before attaching private data.

<!-- page -->

### 17.3 Preserve source and install updates

**Ubuntu · Git checkout only**. Git saves tracked source, not ignored credentials or disks. If you installed from a tarball, keep that exact archive and use Chapter 5 in a different unused destination for Git work.

1. Save files in the editor. Use the read-only commands below. Inspect untracked files too. Do not stage logs, credentials, media or handouts.
2. To keep unfinished work, use a local development branch and add only reviewed files. The example assumes the only requested edit is to README.md. Substitute your own intended filename. A commit needs your local Git author configuration.

```sh
git status --short --branch
git diff
git switch -c local-notes
git add -- README.md
git diff --cached
git commit -m "Save local operating notes"
```

Stop on unexpected staged content. If the branch exists choose a new unused name. A new local commit should appear in `git log -1 --oneline`. Keep an independent source backup too.

### Restore without overwriting work

From a Git checkout containing the checked tag, create a separate worktree. These commands leave the active project and its data in place. Use an unused sibling directory.

```sh
git worktree add --detach ../MallOS-verified v0.7.2-rc.1
cd ../MallOS-verified
git rev-parse --short HEAD
make -j4 all
make reproducible
```

Expect 26bc536 for this kit. Provision fresh test groups or use a separate offline recovery copy. Do not use both methods on one directory.

### Check GitHub for a newer version

In the original authorized checkout use `git fetch origin` and `git log -5 --oneline origin/feature/final-release`. Fetch updates the remote references. Check the approved revision and its migration notes. Create a separate worktree as above using that verified revision and a new destination. Test fresh data first and upgrade only a second backup copy. Keep a known-good source and matching data pair for recovery. Never overwrite newer audit history or run two copies of one identity together.

## 18. Quick reference and FAQ

### Twenty everyday commands

These are alternatives for Ubuntu, starting in your Linux home. Use Chapter 3 before first use. The numbered rows are a lookup list, not a script. Provisioning applies once on an unused tree.

| No. | Command | Use |
|---|---|---|
| 01 | `cd ~/Projects/MallOS` | Enter the installation. |
| 02 | `make verify` | Check vendor inputs. |
| 03 | `make -j4 all` | Build both roles. |
| 04 | `python3 scripts/launcher.py manifest` | Record verified images while stopped. |
| 05 | `make provision` | New Standard identities. |
| 06 | `make provision-five` | New Complete identities. |
| 07 | `python3 scripts/launcher.py diagnostics 3` | Check Standard. |
| 08 | `python3 scripts/launcher.py diagnostics 5` | Check Complete. |
| 09 | `make mall PROFILE=balanced` | Start Standard. |
| 10 | `make mall-five PROFILE=performance` | Start Complete. |
| 11 | `make camera-loss MALL_DIR=private-five` | Fault Complete camera #10. |
| 12 | `make camera-restore MALL_DIR=private-five` | Restore the picture. |
| 13 | `make door-forced MALL_DIR=private` | Fault Standard door #11. |
| 14 | `make door-normal MALL_DIR=private` | Clear the door fault. |
| 15 | `make restart-workstation WS=2` | Reopen closed WS-02. |
| 16 | `make restart-workstation-five WS=6` | Reopen closed WS-06. |
| 17 | `make stop` | Stop Standard. |
| 18 | `make stop-five` | Stop Complete. |
| 19 | `make test ACCEL=tcg` | Disposable boot checks. |
| 20 | `make reproducible` | Compare clean builds. |

**Controls** · Tab and Shift+Tab to move, Enter to act, Escape to dismiss or log out. Left-drag in 3D to rotate and tilt, right-drag to pan, wheel to zoom. Use Reset to recover the camera. Ctrl+Alt+F toggles fullscreen and Ctrl+Alt+G toggles capture.

<!-- page -->

### Before and after each session

**Start** · Verify the kit and Linux path. Install dependencies. Provision once. Run Diagnostics. Pick Standard Balanced for a first run, Performance for a slow host or Quality for detail. Launch once. Check the IDs, TLS and matching handout. Use the standalone [quick start](QUICK_START.md) for a first camera exercise.

**Stop** · Restore injected faults. Wait for confirmations, finish cases and log out. Choose Stop group or the matching Make target. Verify Stopped, empty PIDs and closed guest windows. Check the other size. Keep logs and back up stopped profiles before changes.

### Frequently asked questions

**Can I run the EXE alone?** It needs the INI and a prepared WSL installation. Windows can start a stopped Ubuntu distribution when you open the controller.

**Where do I type Make commands?** In Ubuntu at the root containing Makefile. The guest accepts operator input through its graphical screens.

**Why do two machines show different totals?** Check the signed-in roles, selected filters, freshness and group. A second deployment has its own database.

**Can three stations show all five roles?** Yes, by logging out and changing users. Use Complete to show all five simultaneously.

**Will closing the launcher stop the guests?** No. Reopen it, select the correct size and use Stop group. Closing Core ends its whole group.

**Why did my change disappear?** Check the request outcome, current state and audit sequence. Confirm the group and whether your action was only a draft. Check for delayed data before retrying.

**Can I connect a real device or export a spreadsheet?** Neither is supported. Use only the supplied simulation. The camera still is a private guest file.

### Glossary

- **Host, guest, VM** · The host lends resources to a virtual machine. A guest is the OS booted inside it.
- **WSL 2, WSLg, GTK** · Linux environment on Windows, its graphical integration and the toolkit QEMU uses to display windows.
- **QEMU, OVMF, KVM, TCG** · Virtual hardware, its UEFI firmware, hardware acceleration and software emulation.
- **TLS, CA, enrollment** · Protected transport, certificate authority and the permission for a specific issued workstation to connect.
- **Image, volume, journal** · Boot file, persistent writable disk and the records used to recover interrupted writes.
- **UTC, SKU, PA** · Coordinated Universal Time, stock-keeping unit and public address.
- **SHA-256, PID** · A file digest used to compare bytes and a host process identifier.
