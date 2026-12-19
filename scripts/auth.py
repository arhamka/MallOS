"""Synthetic identities only. Test inputs never enter a normal workstation."""
from pathlib import Path
import struct
import tempfile
from lan import LAN
from provision import issue, write_secret


def fixture(root, node, row, role, mode):
    name, password = row.split()
    write_secret(root/f"{node}.test", struct.pack("<32s64sII",name,password,role,mode))


def run():
    with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),90,"auth-") as lan:
        root = lan.root
        issue(root)
        accounts = (root/"accounts.txt").read_bytes().splitlines()
        fixture(root,2,accounts[1],2,0)
        fixture(root,3,accounts[0],1,1)
        fixture(root,4,accounts[5],3,2)
        server = lan.add("server.img")
        lan.until("Core listening")
        clients = [lan.add("check.img") for _ in range(3)]
        wire = bytearray()

        def capture(node, packet):
            wire.extend(packet)
            return True

        lan.filter = capture
        lan.until("SERVICE exit=0",clients)
        for node,marker in zip(clients,("session login logout verified","lockout verified",
                                        "disabled account rejected")):
            assert marker in node.log()
        for row in accounts:
            name,password = row.split()
            assert password not in wire and name not in wire
            assert all(password not in n.serial.read_bytes() for n in lan.nodes)
        assert "Core listening" in server.log()
        print("PASS guest Argon2id, negative login, lockout, disabled account, token checks and logout")


if __name__ == "__main__":
    run()
