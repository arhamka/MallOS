"""Repeat sign-in, picking, paging and logout without restarting MallShell."""
from pathlib import Path
import re
import tempfile
from database import inspect
from desktop import desktop
from gui import LAN, count, pause
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def sample(log,tag):
    for line in reversed(log.splitlines()):
        if tag in line:
            return {k:int(v) for k,v in re.findall(r"(\w+)=(\d+)",line)}
    raise AssertionError(tag)


def run(root):
    issue(root,3,idle=600)
    prepare(root,rows=facilities())
    account=(root/"accounts.txt").read_text().splitlines()[0]
    samples=[]
    with desktop(root),LAN(root,320,"resource-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            ui=Screen(lan,node)
            for i in range(1,7):
                login(lan,node,account,i)
                ui.nav(1)
                for turn in range(3):
                    ui.click(505,108)
                    ui.click(464,170)
                    pause(lan,.35)
                    ui.click(368,436)
                    count(lan,node,"Twin pick=41 kind=5",3*(i-1)+turn+1)
                    ui.click(857,636)
                    ui.click(818,636)
                    ui.click(511,105)
                ui.nav(10)
                ui.click(349,166)
                count(lan,node,"Report kind=1\n",i)
                ui.click(1190,32)
                count(lan,node,"MallShell logged out",i)
                pause(lan,1.3)
                n=sample(node.log(),"SERVICES devices=")
                c=sample(core.log(),"SERVICES devices=")
                assert not n["dropped"] and n["user_bytes"]==7262208
                assert n["sockets"]==1 and c["sockets"]==4
                for v in (n,c):
                    assert v["apps"]==1 and not any(v[k] for k in ("channels","messages","mappings"))
                samples.append(tuple(v[k] for v in (n,c) for k in ("heap","user_bytes","free","descriptors")))
                print(f"cycle {i} (heap, brk, free pages, fds) station and Core {samples[-1]}",flush=True)
            assert len(set(samples))==1 and node.log().count("Twin allocated bytes=")==1
            assert node.log().count("Twin mode=0")==18 and not sim.commands
            assert not re.search(r"dropped=[1-9]|MallShell offline|MallShell exited",node.log())
    records=inspect(root/"1.raw")
    assert records[24::256].count(8)==records[24::256].count(10)==6
    assert records[24::256].count(26)==18
    print("PASS six sessions, 18 scene cycles and audited picks, no resource drift")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
