"""Independent tenant principals on fresh disposable, isolated guest images."""
from pathlib import Path
import tempfile
from auth import fixture
from database import inspect
from gui import LAN
from mall import facilities,encode
from provision import issue,HEADER,ACCOUNT


def principals(root):
    issue(root,5)
    (root/"mall.bin").write_bytes(encode(facilities()))
    file=root/"accounts.bin"
    data=bytearray(file.read_bytes())
    off=HEADER.size+5*ACCOUNT.size
    row=list(ACCOUNT.unpack_from(data,off))
    assert row[3:6]==[3,0,0]
    row[3:6]=5,2,1
    ACCOUNT.pack_into(data,off,*row)
    file.write_bytes(data)
    return (root/"accounts.txt").read_bytes().splitlines()


def run(root):
    accounts=principals(root)
    for i,(account,mode) in enumerate(((5,27),(5,28),(6,29),(1,30),(5,31)),2):
        fixture(root,i,accounts[account-1],1 if account==1 else 5,mode)
    with LAN(root,110,"stock-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        clients=[lan.add("check.img") for _ in range(2)]
        lan.until("SERVICE exit=0",clients)
        assert sum("Stock race won" in n.log() for n in clients)==1
        assert sum("Stock race conflict" in n.log() for n in clients)==1
        assert "Stock changes verified" in clients[0].log()
        for marker in ("Tenant isolation verified","Admin privacy verified"):
            node=lan.add("check.img")
            lan.until("SERVICE exit=0",[node])
            assert marker in node.log()
    prefix=inspect(root/"1.raw")
    actions=prefix[24::256]
    assert actions.count(33)==11 and actions.count(34)==1 and actions.count(37)==1
    assert actions.count(35)==2 and actions.count(36)==2
    with LAN(root,90,"stock-reboot-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        node=lan.add("check.img",6)
        lan.until("SERVICE exit=0",[node])
        assert "Stock replay verified" in node.log()
        assert "Inventory full and movement ring verified" in node.log()
    final=inspect(root/"1.raw")
    assert final.startswith(prefix) and final[24::256].count(33)==71
    print("PASS two shops, simultaneous writers, unique SKU, exact prices, stock bounds, low and recovery, archive, scoped sync, redacted audit, reboot, capacity")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
