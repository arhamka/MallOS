from pathlib import Path
import tempfile
from lan import LAN
from provision import issue


def run(root):
    with LAN(root, 70, "core-") as lan:
        server = lan.add("server.img")
        lan.until("Core listening", [server])
        clients = [lan.add("check.img") for _ in range(3)]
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
