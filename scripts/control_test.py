"""Simulated lighting and PA commands from real authenticated Ring 3 clients."""
from pathlib import Path
import tempfile

from auth import fixture
from database import inspect
from gui import LAN,pause
from mall import facilities
from provision import issue
from segment import prepare
from simulator import Simulator


def run(root):
    rows=facilities()
    for i in (120,121):
        rows[i-1]=(*rows[i-1][:10],2,*rows[i-1][11:])
    prepare(root,rows=rows)
    issue(root,5)
    accounts=(root/"accounts.txt").read_bytes().splitlines()
    for i,role in enumerate((4,3,2,5,4)):
        fixture(root,i+2,accounts[role-1],role,24 if i==4 else 23)
    with LAN(root,115,"control-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            for action,i in (("fail",123),("timeout",126),("offline",129),
                             ("fail",124),("timeout",127),("offline",133)):
                sim.change(action,i)
            lan.until("device=133 event=21 health=3")
            clients=[lan.add("check.img") for _ in range(4)]
            lan.until("SERVICE exit=0",clients)
            for node,marker in zip(clients,("Lighting and schedule","Announcement verified",
                    "Manager announcement","Tenant controls denied"),strict=True):
                assert marker in node.log()
            log=core.log()
            assert log.count("Timer zone=117 ")==2
            assert [v for i,_,v in sim.commands if i==117]==[100,42,0,63,0]
            assert sorted(i for i,_,_ in sim.commands if i!=117)==[118,123,124,126,127,130]
            assert "device=118 event=20 health=1 bits=11" in log
            assert (root/"simulator.log").read_text().count('"event": "complete"')==2
            for i in (123,124,126,127,129,133):
                assert log.count(f"device={i} event=21 ")==1
                sim.change("online",i)
            pause(lan,1.5)
            for i in (129,133):
                assert f"device={i} event=20 health=1" in core.log()
    rows=inspect(root/"1.raw")
    assert rows[24::256].count(24)==rows[24::256].count(25)==11
    assert rows[24::256].count(30)==1
    with LAN(root,65,"control-replay-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            client=lan.add("check.img",6)
            lan.until("SERVICE exit=0",[client])
            assert "Schedule replay verified" in client.log() and not sim.commands
    assert inspect(root/"1.raw").startswith(rows)
    print("PASS dim, off, override, daily schedule, reboot, PA start/progress/end, denial, protected, invalid, duplicates, timeout, failure, outage and 11 audited commands")


with tempfile.TemporaryDirectory() as tmp:
    run(Path(tmp))
