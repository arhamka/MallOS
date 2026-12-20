"""Drive actual 1280x720 MallShell windows on a dedicated X server."""
import os
import sys
import tempfile
from pathlib import Path
from desktop import desktop,mouse
from gui import LAN,pause,region,shot,keys
from mall import facilities
from mall_sync import login
from pointer import geometry
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


class Screen:
    def __init__(self,lan,node):
        self.lan=lan
        self.node=node
        self.win=mouse("search","--onlyvisible","--name",f"MallOS-workstation-{node.id}")
        assert mouse("getwindowpid",self.win)==str(node.vm.pid)
        mouse("windowraise",self.win,"windowfocus","--sync",self.win)

    def click(self,x,y):
        w,h=geometry(self.win)
        mouse("mousemove","--window",self.win,(x*w+1279)//1280,(y*h+719)//720)
        pause(self.lan,.09)
        mouse("click",1)
        pause(self.lan,.23)

    def nav(self,page):
        self.click(90,150+55*page if page<=6 else 480+44*(page-6))
        assert f"Center page={page} " in self.node.log()

    def capture(self,name):
        return shot(self.lan,self.node,"m6-"+name)


def energy(ui,core,sim):
    lan=ui.lan
    ui.nav(6)
    lan.until("Energy bucket=2 mask=255",[core])
    pause(lan,2)
    initial=ui.capture("energy")
    assert bytes.fromhex("5eead4") in region(initial,728,356,490,132)
    ui.click(860,165)
    bars=ui.capture("history")
    assert region(initial,728,356,490,132)!=region(bars,728,356,490,132)
    ui.click(277,165)
    ui.click(689,165)
    assert region(bars,248,450,360,190)!=region(ui.capture("energy-floor"),248,450,360,190)
    sim.change("peak",116)
    lan.until("state device=116 ",[ui.node])
    lan.until("health=1 bits=2 incident=",[ui.node])
    alarm=ui.capture("abnormal")
    assert bytes.fromhex("ff797c") in region(alarm,494,342,135,38)
    sim.change("offline",116)
    lan.until("device=116 event=20 health=3",[core])
    pause(lan,2)
    missing=ui.capture("energy-offline")
    assert region(alarm,376,342,240,38)!=region(missing,376,342,240,38)
    sim.change("online",116)
    sim.change("normal",116)
    pause(lan,2)
    ui.click(1090,635)
    assert "Center page=1 selection=116" in ui.node.log()
    print("PASS energy history, chart, filters, abnormal, offline and map",flush=True)


def run(root,scenario):
    issue(root,3)
    prepare(root,rows=facilities())
    accounts=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,180,"m6-"+scenario+"-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,accounts[3])
            ui=Screen(lan,node)
            energy(ui,core,sim)
            assert "MallShell offline" not in node.log() and "PANIC" not in core.log()


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    with tempfile.TemporaryDirectory() as tmp, desktop(Path(tmp)):
        run(Path(tmp),sys.argv[1] if len(sys.argv)>1 else "energy")
