"""Run isolated MallOS guests. The host relays Ethernet frames only."""
import argparse
import fcntl
import os
from pathlib import Path
import signal
import tempfile
import time

from lan import LAN
from qemu import GTK
from mallfs import size


def lock(fd):
    try:
        fcntl.flock(fd,fcntl.LOCK_EX | fcntl.LOCK_NB)
        return True
    except BlockingIOError:
        return False


def private_file(path):
    if (path.is_symlink() or not path.is_file() or path.stat().st_uid != os.getuid()
            or path.stat().st_mode & 0o077 or path.stat().st_nlink != 1):
        raise ValueError(f"Expected a private regular file at {path}")


def run(args,fd):
    media = args.directory
    stop = media/".stop"
    if args.stop:
        if lock(fd):
            print("No MallOS network running")
            return
        if not stop.exists():
            with stop.open("xb"):
                pass
        deadline = time.monotonic()+45
        while not lock(fd):
            if time.monotonic() > deadline:
                raise TimeoutError("Launcher has not stopped")
            time.sleep(.1)
        print("MallOS network stopped")
        return
    if not lock(fd):
        raise SystemExit("This MallOS network is already running")
    if stop.exists():
        private_file(stop)
        stop.unlink()
    if stop.is_symlink():
        raise ValueError("Unexpected stop path")
    if os.path.lexists(media/".pending-accounts"):
        raise SystemExit("Incomplete account publication. Resume with make update-accounts.")
    ids = ([1] if args.core else [2] if args.station else list(range(1,args.workstations+2)))
    for i in ids:
        bundle = media/f"{i}.node"
        if not bundle.exists():
            raise SystemExit(f"Missing identity {i} in {media}. For five workstations use "
                             "make provision-five once, then make network-five.")
        private_file(bundle)
        image = media/f"{i}.raw"
        if image.exists() or image.is_symlink():
            private_file(image)
            if image.stat().st_size != size():
                raise ValueError("Expected dedicated MallFS v2 volume")
    if 1 in ids:
        private_file(media/"accounts.bin")
    stopping = False

    def finish(*_):
        nonlocal stopping
        stopping = True

    signal.signal(signal.SIGTERM,finish)
    signal.signal(signal.SIGINT,finish)
    with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),90,"live-",media,
            "none" if args.headless else GTK) as lan:
        group=None
        if args.mall:
            from scenario import Group
            group=Group(lan,args.interval)
        for i in ids:
            lan.add("server.img" if i == 1 else "workstation.img",i)
        ready = False
        while not (stopping or stop.exists()):
            if any(n.vm.poll() == 0 for n in lan.nodes):
                break
            lan.pump()
            if group:
                group.tick(lan.nodes[0])
            if ready:
                if any(n.vm.poll() is not None for n in lan.nodes):
                    raise RuntimeError("Guest exited unexpectedly")
                continue
            def started(n):
                log = n.log()
                if "MallDB rejected" in log or "MallShell exited" in log:
                    raise RuntimeError(f"Startup failure on node {n.id}")
                marker = "Core listening" if n.id == 1 else (
                    "MallShell ready" if args.station else "MallShell secure")
                return marker in log
            if all(started(n) for n in lan.nodes):
                if group and (not group.sim or f"Gateway device={max(group.sim.devices)} " not in lan.nodes[0].log()):
                    continue
                ready = True
                lan.deadline = float("inf")
                print(f"Ready with {len(ids)} guests. Press Ctrl+C to stop this group.",flush=True)
    if stop.exists() and not stop.is_symlink():
        stop.unlink()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory",type=Path,default=Path("private"))
    parser.add_argument("--workstations",type=int,choices=range(1,13),default=3)
    parser.add_argument("--headless",action="store_true")
    parser.add_argument("--interval",type=float,default=1)
    mode = parser.add_mutually_exclusive_group()
    for option in ("core","station","stop","mall"):
        mode.add_argument("--"+option,action="store_true")
    args = parser.parse_args()
    if not .25<=args.interval<=1:
        parser.error("Simulator interval must be between 0.25 and 1 second")
    os.umask(0o077)
    root = args.directory
    if (root.is_symlink() or not root.is_dir() or root.stat().st_uid != os.getuid()
            or root.stat().st_mode & 0o077 or "," in str(root)):
        target = "provision-five" if root == Path("private-five") else "provision"
        raise SystemExit(f"Expected a private directory at {root}. Use make {target} for a new set.")
    fd = os.open(root,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
    try:
        run(args,fd)
    finally:
        os.close(fd)
