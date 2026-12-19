from pathlib import Path
import tempfile
from auth import fixture
from lan import LAN
from provision import issue


def run(root, phase):
    with LAN(root,90,f"registry-{phase}-") as lan:
        accounts = (root/"accounts.txt").read_bytes().splitlines()
        for node in (2,3,4):
            (root/f"{node}.test").unlink(missing_ok=True)
        server = lan.add("server.img")
        lan.until("Core listening")
        if phase == 1:
            fixture(root,3,accounts[2],3,7)
            fixture(root,4,accounts[1],2,17)
            peer = lan.add("check.img",3)
            user = lan.add("check.img",4)
            lan.until("waiting for account change",[user])
            lan.until("waiting for revocation",[peer])
        if phase == 2:
            fixture(root,3,accounts[2],3,5)
            peer = lan.add("check.img",3)
            lan.until("revoked handshake rejected",[peer])
            fixture(root,4,accounts[1],4,0)
            other = lan.add("check.img",4)
            lan.until("session login logout verified",[other])
        if phase < 3:
            fixture(root,2,accounts[0],1,4 if phase == 1 else 6)
            admin = lan.add("check.img",2)
            lan.until("admin transaction verified",[admin])
            if phase == 1:
                lan.until("active revocation verified",[peer])
                lan.until("live account change verified",[user])
        else:
            fixture(root,3,accounts[1],2,0)
            peer = lan.add("check.img",3)
            lan.until("session login logout verified",[peer])
        lan.until("SERVICE exit=0",[n for n in lan.nodes if n != server])
        print("PASS registry phase",phase,flush=True)


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    issue(root)
    for phase in range(1,4):
        run(root,phase)
