# MallOS v1.0.0 — Graphite on Windows

## Everyday use

On a configured machine, put **MallOS.exe** and **MallOS.ini** together
in a local Windows folder. Double-click MallOS.exe. Windows may ask about
an unsigned executable, especially if opened directly through a WSL network
share. Verify the ZIP and executable checksums first. Leave Windows security
settings enabled. The project, boot disks and private data stay on the
Linux filesystem.

Choose Standard for one Core and three workstations or Complete for
one Core and five. Choose a rendering mode and select **Launch MallOS**.
Balanced is the default. Quality favors full detail. Performance reduces
animation and raster work during movement. All modes use the same OS,
accounts, access checks and 76 simulated devices. Allow initialization
to finish before signing in. Watch the status and VM IDs. Core is 1.
A workstation numbered 2 through 6 uses its own disk and identity.

* Select **Diagnostics** to verify the images and prerequisites and read
  recent output. **Logs** opens build/launcher. The project and documentation
  buttons open the selected installation and its docs directory.
* Closing the launcher leaves the group running. Reopening it and selecting
  the same group reconnects to the local controller. Closing Core ends the
  group. **Stop group** stops only the selected deployment.
* A workstation can close independently. **Restart** starts the selected
  closed station or requests a clean QEMU exit and then reopens that station.
  Unsaved form entries are lost. Sign in again. No session token crosses
  the new connection.
* The launcher never provisions a profile. Use **Rebuild** only for development
  after stopping both groups. It runs make and refreshes the local image
  manifest. Normal launches use the prebuilt files.

## Installation and trust boundary

MallOS.exe is a 64-bit Windows Forms controller using Windows .NET Framework
4.x with System.Web.Extensions. The lab build uses the Windows Framework64
v4.0.30319 C# compiler. There is no Electron or separate Node runtime.
Ordinary operation uses the current Windows account. Windows must already
have WSL 2, Ubuntu 24.04 and working WSLg. A fresh OS installation or
enabling virtualization can require administrator help. Inside Ubuntu
the launcher uses /usr/bin/python3, QEMU x86 with GTK, OVMF and Linux
Unix-domain sockets. The simulator runs locally. The x86-64 kernel, UI,
3D renderer, TLS endpoints and application code run inside QEMU.

Edit the two lines in MallOS.ini for the installed distro and Linux project directory.
The launcher expands a leading ~/ with the selected distribution's home
directory using WSL and /bin/pwd. Absolute /home paths also work. Keep the path under /home using letters, digits,
hyphens, underscores, dots and slashes. Do not point the file at an untrusted
directory. The controller invokes the configured installation with the
current account's rights. The ini contains no account passwords.

The Graphite ZIP uses these settings. The original development template in windows/ uses a different directory. Check your copy before launch.

```ini
Distro=Ubuntu-24.04
Project=~/Projects/MallOS
```

For another Windows machine, install the WSL and Ubuntu prerequisites
first. Install these Ubuntu packages during setup. Additional build
dependencies for development and private-desktop testing are in ENVIRONMENT.md.

```sh
sudo apt-get update
sudo apt-get install python3 python3-cryptography libargon2-1 ovmf qemu-system-x86 qemu-system-gui make clang lld llvm nasm mtools
```

For a new installation only, extract the Windows ZIP first. Start in the
extracted folder in Ubuntu. Use an unused destination. The sequence stops
if a project already exists or an integrity check fails.

```sh
(
  set -eu
  umask 077
  sha256sum --check SHA256SUMS
  mkdir -p "$HOME/Projects"
  mkdir "$HOME/Projects/MallOS"
  tar xzf MallOS-source.tar.gz --strip-components=1 -C "$HOME/Projects/MallOS"
  mkdir "$HOME/Projects/MallOS/build"
  cp server.img workstation.img "$HOME/Projects/MallOS/build/"
  cd "$HOME/Projects/MallOS"
  python3 scripts/launcher.py manifest
  make provision
  make provision-five
  python3 scripts/launcher.py diagnostics 5
)
```

Keep the generated operator handouts and entire private directories
private. The first authorized launch of a fresh group creates its writable
volumes. Never use the fresh setup commands over an existing deployment.
For upgrades stop both groups and back up each complete directory before
following RELEASE.md. Never combine a disk from one issuance with a
different identity. The package contains no issued profile or private key.

## Troubleshooting and acceptance

| Observation | Action |
|---|---|
| Check setup | Read the message. Confirm the exact distro in MallOS.ini, the Ubuntu user, project path and installed Python. |
| Image checksum mismatch | Compare the source package SHA256SUMS and the installed files. Restore verified images and regenerate the local manifest. |
| Missing or incomplete profile | Restore the complete stopped backup. Use provisioning only for a new installation. |
| TCG warning | KVM could not create a VM or software execution was selected. Choose Performance. The guest uses one vCPU. |
| Busy | A deployment owns the profile lock or its controller is still starting. Refresh and inspect logs. Do not delete locks or restart all of WSL. |
| No GTK window | Confirm WSLg and qemu-system-gui. The launcher uses the WSLg X11 socket. |
| Storage failure | Stop the group, check host disk contention, and inspect build/launcher and build/auto. Recover on a copy. Never disable flushes. |
| Delayed or reconnecting | Wait for a fresh authenticated probe and synchronization. Review the command result before trying again. Expiry and revocation require sign-in or administrator action. |

For a physical Explorer check, double-click the verified local copy, select
each size in turn, confirm the VM count and verify that Launch is disabled
during a run. Open Diagnostics and Logs. Close one station, restart it, close
the launcher, reopen it and confirm that the other windows persist. Stop
the selected deployment. For the cold-start check use a machine on which
the configured Ubuntu distribution is already stopped, for example before
opening Ubuntu after a normal Windows restart. Double-click the local EXE,
wait for status, launch Complete Balanced and stop it after verifying
all six guests. A subsequent Standard launch is a warm check. Do not stop an active WSL
session to simulate this condition. The Windows test driver uses the shell
open operation and controls its own process only. It cannot verify a physical
double-click or a cold start of its hosting distribution.

## VS Code and terminal

Use VS Code in the WSL project folder. Run **Tasks → Run Task** and choose
a MallOS task. The build task also records the image digests. The Run and
Debug menu has 4-VM Balanced and 6-VM Balanced or Performance configurations.
They use the Python Debugger extension in WSL to start the Linux controller
in the integrated terminal. Pausing that controller interrupts guest traffic.
Use the matching stop task when finished.

```sh
make -j4 all
python3 scripts/launcher.py manifest
make mall PROFILE=balanced
make mall-five PROFILE=performance
make restart-workstation-five WS=6
make stop-five
make stop
```

Use one launch command at a time and a second terminal for stop or restart.
Set ACCEL=tcg explicitly to test the fallback. To rebuild the Windows program
from WSL with the installed compiler, use `bash scripts/windows.sh`. The
output is in build/windows. Preserve your local ini when updating.

## Windows acceptance evidence

The local executable was opened through the Windows shell on 29 December
2026 with Ubuntu already running. The driver used a local Windows TEMP
copy and an ini for a private snapshot directory in WSL. The status
area shows a test path with the user directory abbreviated. The delivered ini points to the
existing installation. Compare the [idle window](evidence/m72/idle.png),
[Standard group](evidence/m72/standard.png), [Complete group](evidence/m72/complete.png)
and [reopened controller](evidence/m72/reopened.png).

The test selected Quality and Performance, read both live Diagnostics
dialogs, rejected duplicate launches and confirmed that only the WS-02
PID changed after restart. It checked that both audit prefixes survived
and that processes, locks and controller sockets were released. The
[missing project](evidence/m72/missing.png) and [absent deployment
script](evidence/m72/dependency.png) produced visible setup errors.
A failed automatic status read gets one retry. The controller never
retries a launch, restart or stop on its own.

On 30 December 2026 the owner confirmed the physical Explorer double-click,
test path, Stopped state and Diagnostics (05.80). A separate cold launch
passed 05.81. PowerShell showed Ubuntu-24.04 change from Stopped to
Running. Complete Balanced reached Core and five secure sign-in screens
under KVM. Both disposable groups were stopped after testing. The
optional Explorer folder windows remain unverified. See the
[Stage 1 evidence](FINAL_STAGE_1_REPORT.md#windows-acceptance) and
[cold-start procedure](FINAL_RELEASE_CHECKLIST.md).
