"""Authenticated concurrent workstations and missed-state recovery."""
from pathlib import Path
import re
import tempfile
import time
import sys
from mall import facilities
from database import inspect
from gui import count, keys, LAN, pause, shot
from provision import issue
from segment import prepare
from simulator import Simulator


def login(lan,node,row,times=1):
    name,password=row.split()
    keys(lan,node,"esc",*name,"tab",*password,"ret")
    count(lan,node,"MallShell plan synced",times)


def run(root,stations,extended=False):
    issue(root,stations)
    prepare(root,rows=facilities() if extended else None)
    accounts=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,180,f"sync{stations}-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root) as sim:
            lan.until("device=115 event=20 health=1")
            clients=[lan.add("workstation.img") for _ in range(stations)]
            lan.until("MallShell secure",clients)
            for i,node in enumerate(clients):
                login(lan,node,accounts[i])
            lan.until(f"online={stations} sessions={stations} stale=0",[server])
            start=time.monotonic()
            sim.change("loss",10)
            # QEMU can flush a serial line between any two digits.
            while not (event:=re.search(r"device=10 event=21 [^\r\n]*seq=(\d+)\r?\n",server.log())):
                lan.pump()
            publish=time.monotonic()
            seq=event[1]
            lan.until(f"state device=10 version={seq} health=1 bits=1",clients[:3])
            elapsed=time.monotonic()-publish
            assert elapsed<2
            print(f"PASS {stations+1} VMs, event {seq} on three stations in {elapsed:.3f}s, fault to display cache {time.monotonic()-start:.3f}s",flush=True)
            for n in clients[3:]:
                assert "state device=10 " not in n.log() and "source=10 action=21" not in n.log()
            if stations==5:
                assert "state device=" not in clients[4].log()
            shot(lan,clients[1],f"manager-fault-{stations}")
            admin=clients[0]
            admin.monitor("set_link nic off")
            lan.until("MallShell offline",[admin])
            sim.change("forced",11)
            lan.until("device=11 event=21",[server])
            lan.until("source=11 action=21",clients[1:3])
            admin.monitor("set_link nic on")
            count(lan,admin,"MallShell secure",2)
            login(lan,admin,accounts[0],2)
            after=admin.log().split("MallShell authenticated role=1")[-1]
            assert "source=11 action=21" in after and "bits=5" in after
            assert all("dropped=0" in n.log() and "MallShell exited" not in n.log() for n in clients)
            shot(lan,admin,f"admin-replay-{stations}")
            print("PASS scoped fault publication, stale state reset and authenticated replay")
    inspect(root/"1.raw")


if __name__=="__main__":
    for stations in (3,5):
        with tempfile.TemporaryDirectory() as tmp:
            run(Path(tmp),stations,"--extended" in sys.argv)
