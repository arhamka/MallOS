"""Verify native side panels and input capture on private GTK."""
from pathlib import Path
import tempfile

from desktop import desktop
from gui import LAN, keys, pause, region
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def exercise(root):
    issue(root,3)
    prepare(root,rows=facilities())
    with desktop(root), LAN(root,120,"shell-panel-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1",[core])
            lan.display=GTK
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,(root/"accounts.txt").read_text().splitlines()[0])
            ui=Screen(lan,node)
            ui.nav(0)
            baseline=ui.capture("shell-home")
            ui.click(880,32)
            options=ui.capture("settings")
            assert region(options,830,108,300,100)!=region(baseline,830,108,300,100)
            ui.click(1174,226)
            ui.click(1174,281)
            assert "compact=1 reduced=1" in node.log()
            keys(lan,node,*(["tab"]*8),"ret")
            pause(lan,.3)
            ui.click(1000,508)
            assert "Display save=1 flags=35" in node.log()
            ui.click(40,210)
            assert "Center page=1 " not in node.log()
            keys(lan,node,"esc")
            pause(lan,.3)
            compact=ui.capture("compact")
            assert region(compact,15,130,164,300)!=region(baseline,15,130,164,300)
            ui.click(37,207)
            assert "Center page=1 " in node.log()
            ui.click(38,39)
            assert "compact=0 reduced=1" in node.log()
            sim.change("loss",10)
            lan.until("health=1 bits=1 incident=",[node])
            pause(lan,.6)
            assert bytes.fromhex("fbbf24") in region(ui.capture("quiet-alert"),833,13,16,16)
            ui.click(831,34)
            ui.capture("notifications")
            ui.click(965,184)
            assert "Center page=4 selection=10 " in node.log()
            print("PASS modal input capture, settings, compact map, Escape and signal notification navigation")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        exercise(Path(tmp))
