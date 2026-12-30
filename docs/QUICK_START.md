# MallOS | Quick Start

**v1.0.0 Graphite · First installation and camera exercise**

Use the checked private candidate v0.7.2-rc.1 on an x64 Windows 11 PC with virtualization enabled. This guide creates a new Standard installation and a separate Complete profile. Work only with simulated equipment.

### 1 · Install Ubuntu and the graphical tools

In **Windows PowerShell as administrator** run `wsl.exe --install -d Ubuntu-24.04` if absent. Restart when prompted. Open Ubuntu 24.04 from Start and create a Linux user and password. In PowerShell run `wsl.exe --update` and `wsl.exe -l -v`. Check Ubuntu-24.04 uses version 2.

**Ubuntu · any folder**. The sudo password is your Linux password. It is invisible while you type. The last line should print X0 present for WSLg.

```sh
sudo apt-get update
sudo apt-get install make clang lld llvm nasm mtools tar gzip less \
  coreutils python3 python3-cryptography libargon2-1 ovmf \
  qemu-system-x86 qemu-system-gui libslirp0
test -S /tmp/.X11-unix/X0 && echo "X0 present"
```

### 2 · Verify and extract the kit

With authorized access, download `MallOS-M7.2-RC-26bc536.zip` from [MallOS](https://github.com/arhamka/MallOS) → Releases → v0.7.2-rc.1. In **PowerShell in Downloads**, run the command below. Compare the full digest. Stop on a mismatch.

```powershell
(Get-FileHash .\MallOS-M7.2-RC-26bc536.zip -Algorithm SHA256).Hash
```

```text
b0c90f9306dc11f4abd9ebd9e4608a5b80c66edda78bb553988cc9ebe2ff0d5b
```

Use Explorer → Extract All into a new local folder. In the extracted folder containing SHA256SUMS, type `powershell` in Explorer's address bar. In that PowerShell window run `wsl.exe -d Ubuntu-24.04`. In Ubuntu run `pwd` and `ls SHA256SUMS` to confirm you are in the kit. If necessary use `cd "/mnt/c/Users/NAME/Downloads/MallOS-Kit"` with your real folder names.

> Keep the verified EXE and INI together. Leave Windows security enabled. Do not reuse anyone else's installed folders, keys or database.

<!-- page -->

### 3 · Prepare a new project once

**Ubuntu · extracted kit**. Run the block as a unit. Require all OK results and Stopped diagnostics. If the destination exists or any step fails, stop and check the [complete manual](USER_MANUAL.md), Chapters 3 and 13.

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
)
```

### 4 · Start Standard and sign in

**Windows**. Edit MallOS.ini beside MallOS.exe to contain these lines with no leading spaces. Double-click the EXE. Choose Standard → Balanced → Diagnostics → Launch MallOS. Expect Running with IDs 1–4. Use Performance on a slow host. If the distribution has another name, match it in the INI.

```ini
Distro=Ubuntu-24.04
Project=~/Projects/MallOS
```

**Terminal alternative**. Instead of the EXE, in Ubuntu run `cd ~/Projects/MallOS` then `make mall PROFILE=balanced`. Leave this terminal open. Wait for Ready with 4 guests.

### 5 · Recover a camera and shut down

1. In a second Ubuntu terminal run `cd ~/Projects/MallOS`. Off camera, use `less private/accounts.txt` and press q when done. At WS-02 check TLS verified. Type `security`, Tab, the matching private password and Enter.
2. Open CCTV → Camera 01 (#10). In the second terminal run `make camera-loss MALL_DIR=private`. Wait for Signal lost. Choose Cases → Acknowledge → Confirm.
3. Run `make camera-restore MALL_DIR=private`. Wait for Condition cleared, then Resolve → Confirm. Return to CCTV and verify fresh frames.
4. Log out. Use **Stop group** or `make stop`. Check all four guests close and `python3 scripts/launcher.py status 3` shows Stopped. Closing the controller alone leaves the guests running.
