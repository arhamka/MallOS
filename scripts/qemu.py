"""Launch MallOS interactively or check serial and framebuffer output headlessly."""

from interaction import interact
import argparse
import fcntl
import sys
import os
from pathlib import Path
import re
import shutil
import subprocess
import struct
import tempfile
import time

OVMF = Path("/usr/share/OVMF")
TIMEOUT = int(os.getenv("BOOT_TIMEOUT", "30"))


GTK = "gtk,show-cursor=off,show-menubar=off"


def pointer_mode():
    mode = os.getenv("POINTER","absolute")
    if mode not in ("absolute","ps2"):
        raise ValueError("POINTER must be absolute or ps2")
    return mode == "absolute"


PROFILES = ("quality","balanced","performance")


def kvm_available():
    # KVM_GET_API_VERSION and KVM_CREATE_VM. A device node alone does
    # not establish permission to create a nested VM under WSL.
    try:
        with open("/dev/kvm","rb+",buffering=0) as kvm:
            if fcntl.ioctl(kvm,0xae00)!=12:
                return False
            os.close(fcntl.ioctl(kvm,0xae01,0))
            return True
    except OSError:
        return False


def accelerator():
    mode=os.getenv("ACCEL","auto")
    if mode=="auto":
        return "kvm" if kvm_available() else "tcg"
    if mode not in ("tcg","kvm"):
        raise ValueError("ACCEL must be auto, kvm or tcg")
    if mode=="kvm" and not kvm_available():
        raise RuntimeError("Cannot create a KVM guest. Check /dev/kvm or use ACCEL=tcg.")
    return mode


def command(image, variables, absolute=False):
    accel=accelerator()
    if accel=="tcg":
        print("Warning: TCG software emulation. Six graphical guests may be slow.",file=sys.stderr,flush=True)
    profile=os.getenv("PROFILE","balanced")
    if profile not in PROFILES:
        raise ValueError("PROFILE must be quality, balanced or performance")
    # With the extra PCI devices and TCG's firmware layout, 128 MiB
    # can leave insufficient contiguous boot space for the initrd.
    station_ram=160 if accel=="tcg" else 128
    ram={"server":192,"workstation":station_ram}.get(image.stem,256)
    print(f"Booting {image} with {accel} {ram} MiB {profile}", flush=True)
    return [
        "qemu-system-x86_64", "-machine", "q35,vmport="+("on" if absolute else "off"), "-m", f"{ram}M",
        "-fw_cfg", f"name=opt/mallos/display,string={PROFILES.index(profile)}",
        "-accel", accel, *(["-cpu", "host"] if accel == "kvm" else []),
        "-no-reboot", "-nic", "none",
        "-drive", f"if=pflash,format=raw,readonly=on,file={OVMF}/OVMF_CODE_4M.fd",
        "-drive", f"if=pflash,format=raw,file={variables}",
        "-drive", f"if=virtio,format=raw,readonly=on,file={image}",
    ]


def check_core(log):
    def rows(kind):
        return [dict((k, int(v)) for k, v in re.findall(r"(\w+)=(\d+)", line))
                for line in log.splitlines() if f"] {kind} " in line]

    stats, vectors = rows("STATS"), rows("VECTORS")
    if len(stats) != 3 or len(vectors) != 3:
        raise RuntimeError("Missing runtime snapshots")
    for s, v in zip(stats, vectors):
        if not (s["allocated"] + s["free"] == s["pages"] and
                s["uptime_ms"] == s["ticks"] * 2 and
                s["ticks"] == v["v32"] and s["faults"] == v["v14"] and
                s["syscalls"] == v["v128"] and
                sum(x for k, x in v.items() if k.startswith("v")) == v["total"]):
            raise RuntimeError(f"Inconsistent accounting {s} {v}")
    first, live, end = stats
    if not (first["ticks"] < live["ticks"] < end["ticks"] and
            end["free"] > first["free"] and end["heap_bytes"] < first["heap_bytes"] and
            end["switches"] >= 20000 and end["preemptions"] >= 150 and
            end["boosts"] >= 18 and end["demotions"] >= 100 and end["idle_ticks"] >= 4 and
            end["faults"] == 6 and end["syscalls"] > 40 and
            all(end[f"q{i}"] == 0 for i in range(4))):
        raise RuntimeError(f"Unexpected scheduler or memory counters {end}")
    workers = re.findall(r"USER pid=(\d+) worker isolated and preempted", log)
    if len(workers) != 2 or len(set(workers)) != 2 or "INFO init status=0" not in log:
        raise RuntimeError("Worker identity or init exit mismatch")
    for pid in workers:
        if f"DENY pid={pid} syscall=10" not in log:
            raise RuntimeError("Missing capability denial")
        if not any(row["pid"] == int(pid) and row["preempted"] and row["ticks"]
                   for row in rows("EXIT")):
            raise RuntimeError(f"No timer preemption recorded for worker {pid}")
    if not rows("PROC") or not any(t["pid"] for t in rows("THREAD")):
        raise RuntimeError("Missing process or thread statistics")
    faults = re.findall(r"FAULT vector=14 error=(\w+) .*?cs=0x23 .*?cr2=(\w+)", log)
    if faults != [("0x6", "0x10000000"), ("0x5", "0xffffffff80000000"),
                  ("0x7", "0x400000"), ("0x15", "0x10000000")]:
        raise RuntimeError(f"Unexpected user page faults {faults}")


def check_serial(log, role):
    patterns = [
        r"INFO MallOS x86_64 kernel entry",
        r"INFO Framebuffer 1280x720x32 pitch=5120",
        r"INFO UEFI64 via Limine 8\.7\.0",
    ]
    if role == "corrupt":
        patterns += [r"PANIC unpack\(p, ?n\)", "PANIC CPU halted"]
        if "init entered" in log:
            raise RuntimeError("Executed a corrupt archive")
    elif role == "invalid":
        patterns += ["PANIC Invalid boot role", "PANIC CPU halted"]
        if "first boot complete" in log:
            raise RuntimeError("Invalid role reached normal boot")
    else:
        patterns += [
            f"INFO MallOS role={role}",
            r"INFO Memory map entries=[1-9]\d* usable_bytes=[1-9]\d*",
            r"INFO HHDM=0x[0-9a-f]+ RSDP=0x[0-9a-f]+ modules=1",
            r"INFO MallOS first boot complete",
            "PASS IST breakpoint and periodic IRQ0",
            "PASS Frame exhaustion and reuse",
            "PASS Paging and controlled page faults",
            "PASS Heap stress and coalescing",
            "PASS Device registry and IO guards",
            "PASS USTAR validation and mount",
            "PASS Thread stacks registers and cleanup",
            "PASS Preemptive MLFQ fairness boosts and idle",
            r"SYNC unlocked=\d+ locked=1024 waits=[1-9]\d*",
            "PASS Process lifecycle ownership and limits",
            "PASS Private address spaces and user ranges",
            "PASS Ring three invalid opcode and privileged instruction",
            "PASS Syscall return validation and denial",
            r"USER pid=\d+ runtime config [1-9]\d*",
            r"USER pid=\d+ VFS verified",
            "PASS IPC delivered=1024",
            "PASS ELF workers isolation and fault containment",
            "FS devices /dev",
            "FS ustar /boot",
            r"SERVICES devices=\d+ .*descriptors=0 .*channels=0 messages=0 mappings=0 .*apps=0 width=1280 height=720 .*",
            "PASS Core checks complete",
        ]
        if "PANIC" in log:
            raise RuntimeError("Unexpected kernel panic")
        check_core(log)
    for pattern in patterns:
        match = re.search(r"\[\+\d+ tsc\] " + pattern + "\n", log)
        if not match:
            raise RuntimeError(f"Missing serial output matching {pattern}")
        log = log[match.end():]


def check_screen(path, role):
    # Sample the 5x7 glyphs in the actual QEMU display, independently of COM1.
    with path.open("rb") as ppm:
        if [ppm.readline().strip() for _ in range(3)] != [b"P6", b"1280 720", b"255"]:
            raise RuntimeError("Unexpected QEMU screen format or size")
        pixels = ppm.read()
    if len(pixels) != 1280 * 720 * 3:
        raise RuntimeError("Incomplete framebuffer capture")

    def glyph(x, y, scale, color):
        def sample(col, row):
            pos = ((y + row * scale) * 1280 + x + col * scale) * 3
            return "#" if pixels[pos:pos + 3] == bytes.fromhex(color) else "."
        return ["".join(sample(c, r) for c in range(5)) for r in range(7)]

    if role in ("invalid","corrupt"):
        actual = glyph(32, 40, 4, "ef4444")  # M in red panic banner
        expected = ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"]
    else:
        actual = glyph(604, 331, 2, "e6edf7")  # S or W in node role
        expected = {
            "server": [".###.", "#...#", "#....", ".###.", "....#", "#...#", ".###."],
            "workstation": ["#...#", "#...#", "#...#", "#...#", "#.#.#", "#.#.#", ".#.#."],
        }[role]
        if glyph(372, 535, 2, "8fa3bf") != ["#####"] + ["..#.."] * 6:
            raise RuntimeError("Missing kernel tick display")
        status = ["#####", "#....", "#....", "####.", "#....", "#....", "#...."]
        if glyph(402, 469, 2, "14b8a6") != status:
            raise RuntimeError("Missing first boot status on framebuffer")
    if actual != expected:
        raise RuntimeError(f"Unexpected {role} framebuffer glyph {actual}")


def format_data(disk):
    block=bytearray(512)
    struct.pack_into("<4sI",block,0,b"MLFS",1)
    check=2166136261
    for byte in block[:508]:
        check=((check^byte)*16777619)&0xffffffff
    struct.pack_into("<I",block,508,check)
    with disk.open("xb") as f:
        f.write(block)
        f.seek(8191*512)
        f.write(bytes(range(256))*2)


def data_drive(disk):
    return ["-drive",f"file={disk},format=raw,if=none,id=data",
            "-device","virtio-blk-pci,drive=data,disable-modern=on,addr=5"]


def smoke_test(cmd, image, cut=False):
    cmd=cmd.copy()
    role = "server" if image.stem=="probe" else image.stem
    sent = False
    serial = image.with_suffix(".log")
    screen = image.with_suffix(".ppm")
    preview = image.with_suffix(".png")
    serial.write_text("")
    screen.unlink(missing_ok=True)
    preview.unlink(missing_ok=True)
    trace = image.with_suffix(".cpu.log")
    monitor = image.with_suffix(".monitor.log")
    cmd += ["-d", "cpu_reset", "-D", str(trace)]
    cmd += ["-display", "none", "-serial", f"file:{serial}", "-monitor", "stdio"]
    start = time.monotonic()
    deadline = start + TIMEOUT
    with monitor.open("wb") as output, subprocess.Popen(
            cmd, stdin=subprocess.PIPE, stdout=output) as vm:
        try:
            while time.monotonic() < deadline:
                log = serial.read_text(errors="replace")
                if image.stem=="probe" and not sent and "inject input" in log:
                    for command in ["mouse_move 35 -20","sendkey shift-a 30","mouse_button 1",
                                    "sendkey left 30","mouse_button 2","sendkey ctrl-alt-x 30",
                                    "mouse_button 4","mouse_button 0"]:
                        vm.stdin.write(f"{command}\n".encode())
                        vm.stdin.flush()
                        time.sleep(0.1)
                    sent = True
                if cut and "Durable MallFS commit before home write" in log:
                    if "persistent value one" not in log:
                        raise RuntimeError("Missing reboot read")
                    vm.kill()
                    vm.wait(timeout=3)
                    print("PASS persisted value after reboot, power cut at log commit")
                    return
                if vm.poll() is not None:
                    debug = trace.read_text(errors="replace") if trace.exists() else ""
                    if "triple fault" in debug.lower():
                        raise RuntimeError("Triple fault during boot")
                    if vm.returncode == 0:
                        raise RuntimeError("Unexpected guest shutdown or reset (-no-reboot)")
                    raise RuntimeError(f"Unexpected QEMU exit {vm.returncode}")
                if "PANIC scheduler deadlock" in log:
                    raise RuntimeError("Scheduler deadlock")
                if "Core checks complete\n" in log or "PANIC CPU halted\n" in log:
                    break
                time.sleep(0.05)
            else:
                vm.communicate(b"info registers\ninfo lapic\ninfo irq\nquit\n", timeout=2)
                raise TimeoutError(f"Boot timed out after {TIMEOUT}s, see {monitor}")
            elapsed = time.monotonic() - start
            capture = f"screendump {screen}\nscreendump {preview} -f png\nquit\n"
            if role=="workstation":
                vm.stdin.write(capture[:-5].encode())
                vm.stdin.flush()
                while time.monotonic()<deadline:
                    state = serial.read_text(errors="replace")
                    if "PANIC" in state or "MallShell exited" in state or vm.poll() is not None:
                        raise RuntimeError("Workstation exited before login")
                    if "MallShell ready" in state:
                        break
                    time.sleep(0.05)
                else:
                    raise TimeoutError("MallShell did not launch")
                print(f"Login ready in {time.monotonic()-start:.2f}s")
                interact(vm,serial,deadline)
                capture="quit\n"
            vm.communicate(capture.encode(),
                           timeout=max(0.1, deadline - time.monotonic()))
            if vm.returncode:
                raise RuntimeError(f"QEMU exited with status {vm.returncode}")
            check_serial(serial.read_text(errors="replace"), role)
            if image.stem=="probe" and "input verified" not in log: raise RuntimeError("Missing input result")
            if image.stem=="probe" and "MallUI verified" not in log: raise RuntimeError("UI probe missing")
            if image.stem=="probe" and "3D quota refusal and 2D recovery verified" not in log:
                raise RuntimeError("No 2D recovery after renderer allocation failure")
            if cut or (image.stem=="probe" and "MallFS verified" not in log):
                raise RuntimeError("Storage probe incomplete")
            check_screen(screen, role)
            if image.stem=="probe":
                pixels=screen.read_bytes().split(b"\n",3)[3]
                for x,y,rgb in [(0,5,"14b8a6"),(30,30,"3b82f6"),(65,65,"162238"),(39,48,"ffffff")]:
                    pos=(y*1280+x)*3
                    if pixels[pos:pos+3].hex()!=rgb: raise RuntimeError(f"Graphics mismatch {x} {y}")
            if not preview.is_file():
                raise RuntimeError("Missing PNG preview")
            screen.unlink()
            print(f"PASS {image.stem} serial and framebuffer ({elapsed:.2f}s to marker)")
        except BaseException:
            vm.kill()
            vm.wait(timeout=3)
            print(serial.read_text(errors="replace")[-2000:])
            raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--recover",action="store_true")
    parser.add_argument("--test", action="store_true")
    parser.add_argument("images", type=Path, nargs="+")
    args = parser.parse_args()
    for image in args.images:
        with tempfile.TemporaryDirectory() as tmp:
            variables = Path(tmp) / "vars.fd"
            shutil.copyfile(OVMF / "OVMF_VARS_4M.fd", variables)
            interactive = not args.test and image.stem == "workstation"
            cmd = command(image, variables, interactive and pointer_mode())
            if interactive:
                cmd += ["-display",GTK]
            if args.test:
                disk = Path(tmp) / "data.raw"
            else:
                directory = Path("disks")
                directory.mkdir(exist_ok=True)
                disk = directory / (image.stem + ".raw")
            if not disk.exists():
                format_data(disk)
            if disk.is_symlink() or not disk.is_file() or disk.stat().st_size!=4194304:
                raise ValueError("Need a dedicated 4 MiB regular file")
            cmd+=data_drive(disk)
            if args.test:
                smoke_test(cmd, image)
                if image.stem=="probe":
                    data=disk.read_bytes()
                    if len(data)!=4194304 or data[-1024:]!=b"W"*512+bytes(range(256))*2:
                        raise RuntimeError("Unexpected disk contents")
                    if args.recover:
                        with disk.open("r+b") as f:
                            f.seek(8189*512)
                            f.write(bytes([1]))
                        smoke_test(cmd, image, cut=True)
                        shutil.copyfile(image.with_suffix(".log"),"build/powercut.log")
                        data=disk.read_bytes()
                        if data[512:516]!=b"LOG1" or data[8192]!=1 or data[1536]!=2:
                            raise RuntimeError("Invalid write ordering")
                        with disk.open("r+b") as f:
                            f.seek(8189*512)
                            f.write(bytes(1))
                        smoke_test(cmd,image)
                        log=image.with_suffix(".log").read_text()
                        if "PASS MallFS replay" not in log or "persistent value two" not in log:
                            raise RuntimeError("Did not recover committed file")
                        with disk.open("r+b") as f:
                            f.seek(8)
                            f.write(bytes([255]))
                        server=Path("build/server.img")
                        before=disk.read_bytes()
                        smoke_test(command(server,variables)+data_drive(disk),server)
                        if "WARN MallFS rejected" not in server.with_suffix(".log").read_text() or before!=disk.read_bytes():
                            raise RuntimeError("Corrupted metadata accepted")
                        print("PASS replay and fail-closed metadata validation")
            else:
                subprocess.run(cmd + ["-serial", "stdio"], check=True)


if __name__ == "__main__":
    main()
