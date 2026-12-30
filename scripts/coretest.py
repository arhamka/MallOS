from pathlib import Path
import tempfile
import time
from lan import LAN
from provision import issue


def start_together(lan, clients):
    # WS-02 deliberately disconnects after its third heartbeat. Boot skew
    # can otherwise consume its entire run before WS-04 even starts TCP.
    # Hold early guests at network initialization, before the relay forwards
    # any packets. Keep the original wall-clock deadline for the whole test.
    waiting = list(clients)
    while waiting:
        if time.monotonic() >= lan.deadline:
            raise TimeoutError(f"Waiting for network initialization on {[n.id for n in waiting]}")
        for node in waiting.copy():
            if f"NET IPv4 10.77.0.{node.id}/24" in node.log():
                node.monitor("stop")
                waiting.remove(node)
        if waiting:
            time.sleep(.01)
    for node in clients:
        node.monitor("cont")


def run(root):
    with LAN(root, 70, "core-") as lan:
        server = lan.add("server.img")
        lan.until("Core listening", [server])
        clients = [lan.add("check.img") for _ in range(3)]
        start_together(lan, clients)
        lan.until("Core concurrent=3", [server])
        lan.until("Core offline node=2", [server])
        lan.until("Core heartbeat verified", clients)
        lan.until("SERVICE exit=0", clients)
        assert all("Core identity verified" in n.log() for n in clients)
        assert "APP /boot/bin/core.elf" in server.log()
        print("PASS Core Server concurrent mTLS, HELLO identity, pre-auth denial and heartbeat")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        issue(root)
        run(root)
