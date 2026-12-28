"""Run isolated MallOS guests. The host relays Ethernet frames only."""
import argparse
import fcntl
import json
import os
from pathlib import Path
import signal
import socket
import subprocess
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


class GroupClosed(Exception):
    pass


class LiveLAN(LAN):
    def closed(self, node):
        # EOF can precede a waitable child. Only the launcher tolerates
        # individual exits. A dropped guest TCP session never reaches here.
        try:
            status = node.vm.wait(timeout=.5)
        except subprocess.TimeoutExpired:
            status = None
        if node.id == 1 or self.single:
            if status != 0:
                raise RuntimeError(f"Guest {node.id} lost its relay port (exit={status})")
            raise GroupClosed
        self.selector.unregister(node.sock)
        self.nodes.remove(node)
        node.stop()
        print(f"Workstation {node.id} exited ({node.vm.returncode})",flush=True)

    def __exit__(self,*args):
        for node in reversed(self.nodes):
            if node.vm.poll() is None:
                try:
                    node.monitor("quit")
                except OSError:
                    pass
        until = time.monotonic()+2
        while time.monotonic()<until and any(n.vm.poll() is None for n in self.nodes):
            time.sleep(.02)
        super().__exit__(*args)


def restart(media, number):
    with tempfile.TemporaryDirectory() as tmp, socket.socket(socket.AF_UNIX,socket.SOCK_DGRAM) as client:
        client.bind(str(Path(tmp)/"reply"))
        client.settimeout(8)
        try:
            client.connect(str(media/".stations"))
            client.send(str(number).encode())
            reply = client.recv(256).decode()
        except OSError as error:
            raise SystemExit(f"Workstation launcher unavailable in {media}: {error}")
        if not reply.startswith("Started "):
            raise SystemExit(reply)
        print(reply)


def station_socket(lan):
    path = lan.media/".stations"
    if path.is_socket():
        path.unlink()  # caller holds the exclusive deployment lock
    control = lan.cleanup.enter_context(socket.socket(socket.AF_UNIX,socket.SOCK_DGRAM))
    control.bind(str(path))
    lan.cleanup.callback(path.unlink,missing_ok=True)
    control.setblocking(False)
    return control


def start_requested(control, lan, ids, ready):
    try:
        data,peer = control.recvfrom(16)
    except BlockingIOError:
        return
    if not peer:
        return
    number = int(data) if data.isdigit() and len(data)<=2 else 0
    if data==b"status":
        argv=lan.nodes[0].vm.args
        reply=json.dumps(dict(ready=ready,profile=os.getenv("PROFILE","balanced"),
                              accelerator=argv[argv.index("-accel")+1],
                              pids={n.id:n.vm.pid for n in lan.nodes if n.vm.poll() is None}))
    elif data.startswith(b"close ") and data[6:].isdigit():
        number=int(data[6:])
        selected=next((n for n in lan.nodes if n.id==number and number in ids[1:]),None)
        if not ready or not selected:
            reply="Station unavailable"
        else:
            try:
                selected.monitor("quit")
                reply="Closing workstation"
            except OSError:
                reply="Station closing"
    elif number<2 or number not in ids:
        reply = "Invalid workstation for this profile"
    elif any(n.id==number for n in lan.nodes):
        reply = f"Workstation {number} already running"
    else:
        try:
            private_file(lan.media/f"{number}.node")
            disk = lan.media/f"{number}.raw"
            private_file(disk)
            if disk.stat().st_size != size():
                raise ValueError("Invalid workstation volume")
            lan.add("workstation.img",number)
            reply = f"Started workstation {number}"
        except (OSError,ValueError) as error:
            reply = f"Start failed: {error}"
    try:
        control.sendto(reply.encode(),peer)
    except OSError:
        pass


def run(args,fd):
    media = args.directory
    stop = media/".stop"
    if args.restart is not None:
        return restart(media,args.restart)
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
    with tempfile.TemporaryDirectory() as tmp, LiveLAN(Path(tmp),90,"live-",media,
            "none" if args.headless else GTK) as lan:
        lan.single = args.core or args.station
        lan.cleanup.callback(stop.unlink,missing_ok=True)
        control = None if lan.single else station_socket(lan)
        group=None
        if args.mall:
            from scenario import Group
            group=Group(lan,args.interval)
        for i in ids:
            lan.add("server.img" if i == 1 else "workstation.img",i)
        ready = False
        while not (stopping or stop.exists()):
            for n in tuple(lan.nodes):
                if n.vm.poll() is not None:
                    lan.closed(n)
            lan.pump()
            if control:
                start_requested(control,lan,ids,ready)
            if group:
                group.tick(lan.nodes[0])
            if ready:
                continue
            def started(n):
                log = n.serial.read_text(errors="replace")
                if "PANIC" in log:
                    n.log()
                if "Gateway storage failure" in log or "VirtIO block timeout" in log:
                    raise RuntimeError(f"Storage failure on node {n.id}. Check disk latency and recover on a copy.")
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
                print(f"Ready with {len(lan.nodes)} guests. Press Ctrl+C to stop this group.",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory",type=Path,default=Path("private"))
    parser.add_argument("--workstations",type=int,choices=range(1,13),default=3)
    parser.add_argument("--headless",action="store_true")
    parser.add_argument("--interval",type=float,default=1)
    mode = parser.add_mutually_exclusive_group()
    for option in ("core","station","stop","mall"):
        mode.add_argument("--"+option,action="store_true")
    mode.add_argument("--restart",type=int,choices=range(2,14))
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
    except GroupClosed:
        pass
    finally:
        os.close(fd)
