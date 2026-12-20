"""Live isolated field telemetry, authenticated history, fault correlation and reboot."""
from pathlib import Path
import re
import tempfile
from auth import fixture
from database import inspect
from gui import LAN,pause
from mall import facilities
from provision import issue
from segment import prepare
from simulator import Simulator


def exercise(root):
    issue(root,5)
    prepare(root,rows=facilities())
    accounts=(root/"accounts.txt").read_bytes().splitlines()
    for i,role in enumerate((4,3,5,1,2)):
        fixture(root,i+2,accounts[role-1],role,22)
    with LAN(root,140,"power-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25,deterministic=True) as sim:
            lan.until("device=139 event=20 health=1")
            lan.until("Energy bucket=2 mask=255")
            nodes=[lan.add("check.img") for _ in range(5)]
            lan.until("SERVICE exit=0",nodes)
            assert sum("Energy integrals verified" in n.log() for n in nodes)==3
            assert sum("Energy denied" in n.log() for n in nodes)==2
            def change(action,condition):
                offset=len(server.log())
                sim.change(action,116)
                while not re.search(r"device=116 "+condition,server.log()[offset:]):
                    lan.pump()
            change("warning","event=21 health=1 bits=1")
            change("peak","event=20 health=1 bits=2")
            pause(lan,1)
            change("normal","event=20 health=1 bits=0")
            change("invalid","event=20 health=1 bits=3")
            change("normal","event=20 health=1 bits=0")
            for fault in ("duplicate","backwards"):
                sim.change(fault,116)
                pause(lan,.75)
            sim.change("reset",116)
            sim.change("normal",116)
            pause(lan,1.5)
            change("offline","event=20 health=2")
            lan.until("device=116 event=20 health=3",[server])
            change("online","event=20 health=1 bits=0")
            assert server.log().count("device=116 event=21 ")==1
            assert int(re.findall(r"rejected=(\d+)",server.log())[-1])>=3
            buckets=re.findall(r"Energy bucket=(\d+) ",server.log())
            assert len(buckets)>=3
    rows=inspect(root/"1.raw")
    alarms=[rows[j:j+256] for j in range(0,len(rows),256) if rows[j+24]==21 and rows[j+36]==116]
    assert len(alarms)==1 and int.from_bytes(alarms[0][92:96],"little")==9400
    with LAN(root,60,"power-reboot-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        assert f"Energy replay buckets={buckets[-1]} latest={buckets[-1]}" in server.log()
    assert inspect(root/"1.raw").startswith(rows)
    print("PASS eight calibrated integrals, five roles, historical queries, invalid, reset, duplicate, reorder, stale/offline, recovery, incident suppression and reboot")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        exercise(Path(tmp))
