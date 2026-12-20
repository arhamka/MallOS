"""Run real simulator reports, faults, timeouts, restart and audit replay."""
from pathlib import Path
import tempfile
from database import inspect
from gui import pause
from lan import LAN
from provision import issue
from segment import prepare
from simulator import Simulator


def test(root):
    issue(root)
    prepare(root)
    with LAN(root,120,"gateway-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,negative=True) as sim:
            lan.until("device=115 event=20 health=1")
            lan.until("rejected=5")
            assert "event=21" not in server.log()
            sim.change("loss",10)
            sim.change("forced",11)
            lan.until("device=10 event=21 health=1 bits=1")
            lan.until("device=11 event=21 health=1 bits=5")
            pause(lan,1.5)
            sim.change("normal",10)
            sim.change("held",13)
            lan.until("device=13 event=21 health=1 bits=9")
            sim.change("offline",15)
            lan.until("device=15 event=20 health=2")
            lan.until("device=15 event=21 health=3")
            sim.change("online",15)
            lan.until("device=15 event=20 health=1 bits=0 incident="+server.log().split("device=15 event=21 health=3 bits=0 incident=")[1].split()[0])
        with Simulator(root):
            while server.log().count("Gateway challenge sent")<2:
                lan.pump()
            pause(lan,1.6)
            assert server.log().count("device=10 event=21 ")==1
    rows=inspect(root/"1.raw")
    assert [r for r in range(0,len(rows),256) if rows[r+24]==21].__len__()==4
    with LAN(root,80,"gateway-reboot-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root):
            lan.until("device=115 event=20 health=1")
    assert inspect(root/"1.raw").startswith(rows)
    print("PASS 52 live devices, unknown/size/MAC/replay rejection, fault correlation, timeout, reconnect, reboot and audit")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        test(Path(tmp))
