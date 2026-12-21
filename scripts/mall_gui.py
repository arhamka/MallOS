"""Click the native command center in QEMU GTK and verify state and pixels."""
import os
import re
import tempfile
from pathlib import Path
from database import inspect
from desktop import desktop, mouse
from gui import LAN, keys, pause, region, shot
from mall_sync import login
from pointer import geometry
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator, pixels


def run(root):
    issue(root,3)
    prepare(root)
    accounts=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,210,"center-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root) as sim:
            lan.until("device=115 event=20 health=1")
            manager=lan.add("workstation.img")
            tenant=lan.add("workstation.img")
            lan.display=GTK
            sec=lan.add("workstation.img")
            lan.until("MallShell secure",[manager,tenant,sec])
            for node,idx in [(manager,1),(tenant,4),(sec,2)]:
                login(lan,node,accounts[idx])
            win=mouse("search","--onlyvisible","--name",f"MallOS-workstation-{sec.id}")
            assert mouse("getwindowpid",win)==str(sec.vm.pid)
            mouse("windowraise",win,"windowfocus","--sync",win)
            def click(x,y):
                w,h=geometry(win)
                mouse("mousemove","--window",win,(x*w+1279)//1280,(y*h+719)//720)
                pause(lan,.07)
                mouse("click",1)
                pause(lan,.2)
            def capture(name):
                return shot(lan,sec,"m5-"+name)
            def nav(page):
                click(92,150+page*55)
                assert f"Center page={page}" in sec.log()
            def confirm(op):
                click(1100,628)
                assert f"confirmation device=11 op={op}" in sec.log()
                capture("confirm-"+str(op))
                click(765,400)
            print("PASS three roles synchronized",flush=True)
            capture("overview")
            shot(lan,tenant,"m5-tenant")
            nav(1)
            plans=set()
            for j in range(4):
                click(285+130*j,168)
                plans.add(region(capture(f"floor-{j}"),232,210,700,400))
            assert len(plans)==4
            click(400,168)
            click(266,272)
            assert "kind=4 zoom=1" in sec.log()
            capture("shop")
            click(473,406)
            assert "kind=3 zoom=1" in sec.log()
            capture("zone")
            click(283,167)
            click(292,349)
            assert "select=10 kind=5 zoom=1" in sec.log()
            normal=capture("map")
            click(903,646)
            click(1063,646)
            click(409,488)
            assert "select=11 kind=6 zoom=2" in sec.log()
            capture("zoom")
            click(910,646)
            mouse("key","ctrl+alt+f")
            pause(lan,.7)
            assert geometry(win)==(1600,900)
            click(292,349)
            assert sec.log().count("select=10 kind=5 zoom=1")==2
            sim.change("loss",10)
            lan.until("source=10 action=21",[manager,sec])
            pause(lan,.55)
            fault=capture("map-fault")
            assert region(normal,275,334,34,30)!=region(fault,275,334,34,30)
            click(1040,560)
            unavailable=capture("loss")
            sim.change("normal",10)
            pause(lan,2)
            image=capture("cctv")
            assert region(image,848,349,312,208)!=region(unavailable,848,349,312,208)
            # All 384 sampled framebuffer cells must match one of the 24
            # actual phases of simulator camera 10, including its stripe.
            palette="0b1220 075264 146675 239b9c 55b2ae 9adfc8 224374 295397 3875ad 588ec2 89acd0 58427f 7966b1 a99ace c6b7dc e6edf7".split()
            values=[palette.index(region(image,850+x*13,351+y*13,1,1).hex())
                    for y in range(16) for x in range(24)]
            packed=bytes(16*a+b for a,b in zip(values[::2],values[1::2]))
            assert packed in [pixels(10,k) for k in range(24)]
            pause(lan,1.2)
            assert region(image,848,349,312,208)!=region(capture("cctv-next"),848,349,312,208)
            print("PASS map, selection, zoom/pan, fullscreen, live signal loss and synthetic frame change",flush=True)
            click(1160,631)
            capture("export-confirm")
            click(481,400)
            assert "Core exported" not in lan.nodes[0].log()
            click(1160,631)
            click(766,400)
            lan.until("Core exported camera=10 audit=",[lan.nodes[0]])
            capture("export")
            click(1140,168)
            pause(lan,1.5)
            grid=capture("grid")
            tiles=[region(grid,242+508*(j%2),216+216*(j//2),264,176) for j in range(4)]
            assert len(set(tiles))==4 and all(bytes.fromhex("e6edf7") in tile for tile in tiles)
            click(1160,662)
            pause(lan,1.3)
            assert region(capture("grid-next"),242,216,264,176)!=tiles[0]
            nav(3)
            capture("doors")
            click(1100,628)
            click(480,400)
            assert not sim.commands
            confirm(24)
            lan.until("outcome=2",[sec,manager])
            assert len(sim.commands)==1 and sim.commands[0][0]==11
            capture("locked")
            shot(lan,manager,"m5-manager-command")
            sim.change("forced",11)
            lan.until("source=11 action=21",[sec,manager])
            pause(lan,.6)
            nav(4)
            click(420,336)
            capture("incident")
            confirm(25)
            lan.until("stage=2",[sec,manager])
            sim.change("normal",11)
            pause(lan,2)
            confirm(26)
            lan.until("stage=3",[sec,manager])
            capture("resolved")
            nav(5)
            click(330,170)
            keys(lan,sec,*"yuzu")
            assert "search length=4" in sec.log()
            capture("directory")
            click(937,170)
            filtered=capture("filtered")
            assert bytes.fromhex("5eead4") not in region(filtered,640,272,130,30)
            shot(lan,core,"m5-core")
            assert "state device=" not in tenant.log()
            for node in (sec,manager,tenant):
                assert not re.search(r"dropped=[1-9]",node.log())
            print("PASS cancelled and confirmed command, manager propagation, forced event, ACK, restore, resolution, search and filter")
    rows=inspect(root/"1.raw")
    assert {21,22,23,24,25,26}<=set(rows[24::256])
    # Restart with the durable registry, history, credentials and new TCP connection.
    with LAN(root,100,"center-replay-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root):
            lan.until("device=115 event=20 health=1")
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,accounts[2])
            assert re.search(r"state device=11 .*stage=3 outcome=2",node.log())
    assert inspect(root/"1.raw").startswith(rows)
    print("PASS reboot, workstation reauthentication, simulator reconnect and durable command and resolution")


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    with tempfile.TemporaryDirectory() as tmp, desktop(Path(tmp)):
        run(Path(tmp))
