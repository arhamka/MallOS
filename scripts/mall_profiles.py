"""Five real GTK sign-ins on disposable four- and six-guest demo copies."""
import os
import re
import tempfile
from pathlib import Path

from accounttest import snapshot,submit
from database import inspect
from incident_test import fault_event
from desktop import desktop,mouse
from gui import LAN,shot,count,pause,region,color
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator
from mall import facilities


def window(node):
    win=mouse("search","--onlyvisible","--name",f"MallOS-workstation-{node.id}")
    assert mouse("getwindowpid",win)==str(node.vm.pid)
    return win


def run(root,source,n):
    media=root/"media"
    if source.exists():
        snapshot(source,media)
    else:
        media.mkdir(mode=0o700)
        issue(media,n)
    disk=media/"1.raw"
    old=inspect(disk) if disk.exists() else b""
    accounts=(media/"accounts.txt").read_text().splitlines()
    prepare(root,rows=facilities())
    with LAN(root,180,f"profiles{n}-",media) as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            nodes=[lan.add("workstation.img") for _ in range(n)]
            lan.until("MallShell secure",nodes)
            assert len(accounts)>=5
            for i,row in enumerate(accounts[:5]):
                node=nodes[i%n]
                win=window(node)
                submit(lan,win,*row.split())
                count(lan,node,"MallShell plan synced",1+i//n)
                assert f"MallShell authenticated role={i+1}" in node.log()
                if i+n<5:
                    mouse("key","Escape")
                    lan.until("MallShell logged out",[node])
                    pause(lan,.2)
            lan.until(f"online={n} sessions={n} stale=0",[server])
            security=nodes[2]
            win=window(security)
            # Keyboard focus alone can precede the window manager's restack.
            # Verify the actual guest cursor before sending a single click.
            mouse("windowactivate","--sync",win)
            assert mouse("getwindowfocus")==win
            def click(x,y):
                mouse("mousemove","--window",win,x,y)
                image=shot(lan,security,f"m5-target-{n}-{x}-{y}")
                color(image,x,y,"f5f5f7")
                color(image,x+2,y+8,"ffffff")
                mouse("click",1)

            click(92,205)
            lan.until("Center page=1",[security])
            before=len(server.log())
            sim.change("loss",10)
            while not (event:=fault_event(old,server.log()[before:],10,1)):
                lan.pump()
            lan.until(event,nodes[:3] if n==5 else [security])
            pause(lan,1)
            for i in (3,4):
                scoped=nodes[i%n].log().split(f"MallShell authenticated role={i+1}")[-1]
                assert "source=10 action=" not in scoped and "state device=10 " not in scoped
            shot(lan,security,f"m5-load-{n}")
            click(92,260)
            lan.until("Center page=2",[security])
            click(425,329)
            lan.until("Center select=12 kind=5",[security])

            def stripe(state):
                image=shot(lan,security,f"m5-camera-{state}-{n}")
                return bytes.fromhex("e6edf7") in region(image,848,349,312,208)

            pause(lan,1)
            assert stripe("live")
            # A busy host can already have logged transient stale states.
            # Match the new change by sequence in Core and the authorized UI.
            def transition(event,health,offset):
                pattern=rf"device=12 event={event} health={health} [^\r\n]*seq=(\d+)\r?\n"
                while not (match:=re.search(pattern,server.log()[offset:])):
                    lan.pump()
                lan.until(f"state device=12 version={match[1]} health={health}",[security])

            before=len(server.log())
            sim.change("offline",12)
            transition(20,2,before)
            assert not stripe("stale")
            while not (event:=fault_event(old,server.log()[before:],12,0,3)):
                lan.pump()
            lan.until(event,[security])
            transition(int(event.split("=")[-1]),3,before)
            assert not stripe("offline")
            before=len(server.log())
            sim.change("online",12)
            transition(20,1,before)
            pause(lan,1)
            assert stripe("restored")
            for node in nodes:
                drops=re.findall(r"dropped=(\d+)",node.log())
                assert drops and all(d=="0" for d in drops)
            counters=re.findall(r"Field reports=(\d+) rejected=(\d+) frames=(\d+)",server.log())
            reports,rejected,frames=map(int,counters[-1])
            assert reports>76 and frames>24 and rejected==0
            assert "Gateway storage failure" not in server.log()
            print(f"PASS {n+1} guests, five GTK roles, 250 ms simulator interval, "
                  f"{reports} reports, {frames} frames, scoped signal event and no dropped input")
    assert inspect(disk).startswith(old)


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    for profile,n in (("private",3),("private-five",5)):
        with tempfile.TemporaryDirectory() as tmp,desktop(Path(tmp)):
            run(Path(tmp),Path(profile),n)
