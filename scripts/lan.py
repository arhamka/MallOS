"""Bounded QEMU LAN on private inherited socket pairs, no host IP stack."""
from pathlib import Path
import selectors
import signal
import threading
from contextlib import ExitStack
import os
import secrets
import shutil
import socket
import struct
import subprocess
import tempfile
import time

from qemu import command, data_drive, OVMF, pointer_mode
from mallfs import create


class Node:
    def __init__(self, root, node, image, prefix, media, display):
        self.id = node
        self.base = root / f"{prefix}{image.stem.split('-')[0]}-{node}"
        self.serial = self.base.with_suffix(".log")
        self.serial.write_text("")
        variables = root / f"{node}.fd"
        shutil.copyfile(OVMF / "OVMF_VARS_4M.fd", variables)
        disk = media / f"{node}.raw"
        if not disk.exists():
            create(disk)
        seed = root / f"{node}.seed"
        with seed.open("wb") as f:
            os.fchmod(f.fileno(),0o600)
            f.write(secrets.token_bytes(48))
        self.sock, guest = socket.socketpair()
        self.buf = bytearray()
        self.send = bytearray()
        with guest:
            fd = guest.fileno()
            fault = root / f"{node}.fault"
            drive = f"blkdebug:{fault}:{disk}" if fault.exists() else disk
            absolute = image.stem == "workstation" and display != "none" and pointer_mode()
            args = command(image, variables, absolute) + data_drive(drive) + [
                "-fw_cfg", f"name=opt/mallos/seed,file={seed}",
                "-name", f"MallOS-{image.stem}-{node}", "-display", display,
                "-monitor", "stdio", "-serial", f"file:{self.serial}",
                "-d", "cpu_reset", "-D", str(self.base.with_suffix(".cpu")),
                "-netdev", f"socket,id=lan,fd={fd}",
                "-device", f"virtio-net-pci,id=nic,addr=6,disable-modern=on,netdev=lan,mac=52:54:00:4d:34:{node:02x}"]
            config = media / f"{node}.node"
            if config.exists():
                args += ["-fw_cfg", f"name=opt/mallos/node,file={config}"]
            plan = root / "mall.bin"
            if node == 1 and plan.exists():
                args += ["-fw_cfg", f"name=opt/mallos/mall,file={plan}"]
            if node == 1 and (root/"device.ports").exists():
                from segment import arguments
                args += arguments(root)
            bootstrap = media / "accounts.bin"
            if node == 1 and bootstrap.exists():
                args += ["-fw_cfg", f"name=opt/mallos/accounts,file={bootstrap}"]
            check = root / f"{node}.test"
            if image.stem == "check" and check.exists():
                args += ["-fw_cfg", f"name=opt/mallos/check,file={check}"]
            if "tcg" in args:
                args += ["-cpu", "qemu64,+rdrand"]
            self.vm = subprocess.Popen(args, pass_fds=(fd,), stdin=subprocess.PIPE, stdout=subprocess.DEVNULL)
        self.sock.setblocking(False)

    def monitor(self, cmd):
        self.vm.stdin.write((cmd+"\n").encode())
        self.vm.stdin.flush()

    def log(self):
        log = self.serial.read_text(errors="replace")
        if self.vm.poll() is not None or "PANIC" in log:
            reason = "panic" if "PANIC" in log else "unexpected shutdown/reset"
            if "triple fault" in self.base.with_suffix(".cpu").read_text().lower():
                reason = "triple fault"
            raise RuntimeError(f"VM {self.id} {reason}\n{log[-900:]}")
        return log

    def stop(self):
        self.sock.close()
        if self.vm.poll() is None:
            self.vm.terminate()
            try:
                self.vm.wait(timeout=3)
            except subprocess.TimeoutExpired:
                self.vm.kill()
                self.vm.wait(timeout=3)
        self.vm.stdin.close()
        reports = Path("build") / os.getenv("ACCEL","auto")
        reports.mkdir(exist_ok=True)
        for ext in (".log", ".cpu"):
            source = self.base.with_suffix(ext)
            if source.exists():
                shutil.copyfile(source, reports/source.name)


class LAN:
    def __init__(self, root, timeout=45, prefix="", media=None, display="none"):
        self.media = media or root
        self.display = display
        self.prefix = prefix
        self.root = root
        self.nodes = []
        self.selector = selectors.DefaultSelector()
        self.cleanup = ExitStack()
        self.cleanup.callback(self.stop_nodes)
        self.deadline = time.monotonic()+timeout
        self.filter = lambda node, data: True

    def add(self, image, number=None):
        number = number or len(self.nodes)+1
        if not 1 <= number <= 32 or any(n.id == number for n in self.nodes):
            raise ValueError("Invalid or duplicate LAN address")
        node = Node(self.root, number, Path("build") / image, self.prefix, self.media, self.display)
        self.nodes.append(node)
        self.selector.register(node.sock, selectors.EVENT_READ, node)
        return node

    def stop_nodes(self):
        with ExitStack() as stack:
            for node in self.nodes:
                stack.callback(node.stop)

    def closed(self, node):
        # Strict by default for automated guest tests.
        node.log()
        raise RuntimeError("Unexpected port closure")

    def pump(self):
        if time.monotonic() > self.deadline:
            for n in self.nodes:
                n.monitor("info registers\ninfo irq")
                print(n.log()[-600:])
            time.sleep(.1)
            raise TimeoutError("LAN deadline exceeded")
        for key, events in self.selector.select(.01):
            n = key.data
            try:
                data = n.sock.recv(65536)
            except ConnectionError:
                data = b""
            if not data:
                self.closed(n)
                continue
            n.buf.extend(data)
            while len(n.buf) >= 4:
                length, = struct.unpack_from(">I", n.buf)
                if length > 65536:
                    raise ValueError("Invalid socket frame")
                if len(n.buf) < length+4:
                    break
                packet = bytes(n.buf[:length+4])
                del n.buf[:length+4]
                if self.filter(n, packet[4:]):
                    # Switch Core unicast by the fixed guest MAC. Keep
                    # broadcasts and never bridge two workstation ports.
                    target=packet[9] if length>=6 and packet[4:9]==b"\x52\x54\x00\x4d\x34" else 0
                    for peer in self.nodes:
                        if (peer != n and (peer.id == 1 or n.id == 1)
                                and (not target or peer.id==target)
                                and len(peer.send)+len(packet)<=1048576):
                            peer.send.extend(packet)
        for n in tuple(self.nodes):
            if n.send:
                try:
                    del n.send[:n.sock.send(n.send)]
                except BlockingIOError:
                    pass
                except ConnectionError:
                    self.closed(n)

    def until(self, marker, nodes=None):
        while True:
            self.pump()
            logs = {n.id:n.log() for n in self.nodes}
            if all(marker in logs[n.id] for n in (nodes or self.nodes)):
                return

    def __enter__(self):
        if threading.current_thread() == threading.main_thread() and signal.getsignal(signal.SIGTERM) == signal.SIG_DFL:
            def terminate(*_):
                raise SystemExit(143)
            old = signal.signal(signal.SIGTERM,terminate)
            self.cleanup.callback(signal.signal,signal.SIGTERM,old)
        return self

    def __exit__(self, *_):
        self.selector.close()
        self.cleanup.close()


def ethernet():
    with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp)) as lan:
        a, b = [lan.add("nettest.img") for _ in range(2)]
        lan.until("PASS TX backpressure and bounds")
        lan.until("PASS Ethernet exchange")
        a.monitor("set_link nic off")
        lan.until("NET link down", [a])
        a.monitor("set_link nic on")
        lan.until("NET link up", [a])
        a.send.extend(struct.pack(">I", 1600) + b"\xff"*6 + bytes(1594))
        lan.until("PASS RX bounds and link recovery", [a])
        for n in a, b:
            print(*[line for line in n.log().splitlines() if " NET " in line or "Ethernet" in line], sep="\n")


if __name__ == "__main__":
    ethernet()
