"""Measure actual dynamic scene draws. Time each guest from its own serial markers."""
from pathlib import Path
import re
import time
import tempfile
from desktop import desktop, mouse
from gui import LAN, pause
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def benchmark(lan,nodes):
    start={}
    markers={}
    for node in nodes:
        ui=Screen(lan,node)
        markers[node]=len(node.log())
        mouse("mousemove","--window",ui.win,670,104)
        pause(lan,.15)
        mouse("click",1)
        lan.until("Orbit begin",[node])
        while "Orbit begin" not in node.log()[markers[node]:]:
            lan.pump()
        start[node]=time.monotonic()
    while start:
        lan.pump()
        for node in list(start):
            m=re.search(r"Orbit end frames=(\d+) elapsed=(\d+) render=(\d+) max=(\d+) performance=(\d+)",node.log()[markers[node]:])
            if not m:
                continue
            duration=time.monotonic()-start.pop(node)
            frames,ticks,draw,peak,quality=map(int,m.groups())
            assert ticks>=4000 and frames>=10 and duration>6
            assert not re.search("dropped=[1-9]",node.log())
            print(f"PASS {len(nodes)} active node {node.id} performance={quality} {frames} frames "
                  f"in {duration:.3f}s {frames/duration:.2f} FPS {duration*1000/frames:.1f} ms/frame "
                  f"raster mean/max {draw*2/frames:.2f}/{peak*2} guest ms",flush=True)


def run(root):
    issue(root,3,idle=600)
    prepare(root,rows=facilities())
    rows=(root/"accounts.txt").read_text().splitlines()
    with desktop(root), LAN(root,185,"orbit-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25):
            lan.until("device=139 event=20 health=1",[core])
            lan.display=GTK
            nodes=[lan.add("workstation.img") for _ in range(2)]
            lan.until("MallShell secure",nodes)
            for i,node in enumerate(nodes):
                login(lan,node,rows[i])
                ui=Screen(lan,node)
                ui.nav(1)
                ui.click(505,106)
                lan.until("Twin geometry floors=4",[node])
            benchmark(lan,nodes[:1])
            benchmark(lan,nodes)
            for node in nodes:
                ui=Screen(lan,node)
                ui.click(882,32)
                ui.click(1170,336)
                ui.click(1170,392)
                ui.click(1000,507)
                assert "Display save=1 flags=12" in node.log()
                ui.click(1208,116)
            benchmark(lan,nodes)
            assert "online=76 pending=0" in core.log()
    with desktop(root), LAN(root,90,"pref-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        lan.display=GTK
        node=lan.add("workstation.img")
        lan.until("MallShell secure",[node])
        login(lan,node,rows[0])
        Screen(lan,node).nav(1)
        lan.until("Twin geometry floors=4",[node])
        assert "Display preferences=12" in node.log()
        print("PASS station preferences reloaded from MallFS after reboot")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
