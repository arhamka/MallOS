"""Authenticated report pagination and role isolation across Core replay."""
from pathlib import Path
import tempfile

from auth import fixture
from database import inspect
from gui import LAN
from mall import facilities
from provision import issue
from segment import prepare
from simulator import Simulator

with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    issue(root,5)
    prepare(root,rows=facilities())
    accounts=(root/"accounts.txt").read_bytes().splitlines()
    for role in range(1,6):
        fixture(root,role+1,accounts[role-1],role,32)
    with LAN(root,65,"activity-create-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            sim.change("loss",10)
            sim.change("peak",116)
            lan.until("device=10 event=21 health=1")
            lan.until("device=116 event=21 health=1")
            lan.until("device=139 event=20 health=1")
    data=inspect(root/"1.raw")
    with LAN(root,100,"activity-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("Gateway challenge sent")
            nodes=[lan.add("check.img") for _ in range(5)]
            lan.until("SERVICE exit=0",nodes)
            assert all("Scoped report pages verified" in n.log() for n in nodes[:4])
            assert "Private reports only" in nodes[4].log()
            # Replay invalidates previously fresh state exactly once.
            live=core.log().split("Gateway challenge sent",1)[1]
            assert "health=2 " not in live and "health=3 " not in live
    assert inspect(root/"1.raw").startswith(data)
    print("PASS persistent report pages, strictly descending cursor, two incident types, five roles, denied and invalid reads")
