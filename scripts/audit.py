"""Exercise authorized reads, independent verification and a small full volume."""
from pathlib import Path
import struct
import tempfile
from auth import fixture
from database import boot, inspect
from lan import LAN
from mallfs import create
from provision import issue


def run(root, full):
    issue(root)
    disk = root/"1.raw"
    accounts = (root/"accounts.txt").read_bytes().splitlines()
    if full:
        create(disk, blocks=8)
        fixture(root,2,accounts[4],5,16)
    else:
        for i,mode in enumerate((15,15,2)):
            fixture(root,i+2,accounts[i if i<2 else 5],i+1,mode)
    with LAN(root,90,"full-" if full else "audit-") as lan:
        server = lan.add("server.img")
        lan.until("Core listening")
        clients = [lan.add("check.img") for _ in range(1 if full else 3)]
        lan.until("SERVICE exit=0",clients)
        if full:
            assert "audit full verified" in clients[0].log()
        else:
            assert "audit query verified" in clients[0].log()
            assert "audit denial verified" in clients[1].log()
            for n in clients:
                lan.until(f"Core offline node={n.id}",[server])
    rows = inspect(disk)
    for row in accounts:
        assert row.split()[1] not in rows
    if full:
        assert len(rows) == 128*256
        boot(root,"MallDB rejected")
        assert rows == inspect(disk)
        return
    actions = [struct.unpack_from("<6I",rows,i+24) for i in range(0,len(rows),256)]
    assert {3,8,9,10,11,16} <= {a[0] for a in actions}
    assert (11,2,3,0,4,4) in actions
    assert any(a[:3] == (16,1,2) and a[5] == 4 for a in actions)
    boot(root,"Core listening")
    assert inspect(disk)[:-256] == rows


for full in (False,True):
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp),full)
print("PASS restricted audit reads, persistent chain, redaction and fail-closed full volume")
