"""Isolated QEMU user segment. Forward to Core only from host loopback."""
import os
import secrets
import socket
from mall import layout, encode


def prepare(root, negative=False, rows=None):
    (root/"mall.bin").write_bytes(encode(rows or layout()))
    with (root/"gateway.key").open("xb") as f:
        os.fchmod(f.fileno(),0o600)
        f.write(secrets.token_bytes(32))
    ports = []
    holders = []
    for guest in ([9000,8443] if negative else [9000]):
        sock = socket.socket()
        sock.bind(("127.0.0.1",0))
        holders.append(sock)
        ports.append((sock.getsockname()[1],guest))
    for s in holders:
        s.close()
    (root/"device.ports").write_text(" ".join(str(host) for host,_ in ports))
    return [host for host,_ in ports]


def arguments(root):
    ports = list(map(int,(root/"device.ports").read_text().split()))
    forwarding = "".join(f",hostfwd=tcp:127.0.0.1:{h}-10.78.0.1:{g}"
                         for h,g in zip(ports,[9000,8443]))
    return ["-netdev","user,id=field,restrict=on,net=10.78.0.0/24"+forwarding,
            "-device","virtio-net-pci,id=fieldnic,addr=7,disable-modern=on,netdev=field,mac=52:54:00:4d:35:01",
            "-fw_cfg",f"name=opt/mallos/gateway,file={root/'gateway.key'}"]
