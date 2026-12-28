"""Exercise the guest 3D viewport using real QEMU GTK pointer events."""
from pathlib import Path
import tempfile
from desktop import desktop, mouse
from gui import LAN, keys, pause, region
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def run(root):
    issue(root,3,idle=600)
    prepare(root,rows=facilities())
    with desktop(root), LAN(root,160,"twin-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1",[core])
            lan.display=GTK
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,(root/"accounts.txt").read_text().splitlines()[0])
            ui=Screen(lan,node)
            ui.nav(1)
            def capture(name):
                return region(ui.capture("twin-"+name),226,199,726,410)
            def move(x,y):
                mouse("mousemove","--window",ui.win,x,y)
                pause(lan,.09)
            def drag(button,x,y,dx,dy):
                move(x,y)
                mouse("mousedown",button)
                pause(lan,.1)
                for j in range(1,9):
                    move(x+dx*j//8,y+dy*j//8)
                mouse("mouseup",button)
                pause(lan,.35)
            flat=capture("2d")
            ui.click(510,108)
            full=capture("building")
            assert "Twin geometry floors=4" in node.log() and full!=flat
            drag(1,385,440,204,-68)
            rotated=capture("rotated")
            assert "Twin drag=1" in node.log() and rotated!=full
            assert node.log().count("Twin pick=")==1
            drag(3,420,410,70,34)
            assert "Twin drag=2" in node.log() and capture("pan")!=rotated
            mouse("click",4)
            pause(lan,.45)
            assert "scale=66" in node.log()
            capture("zoom")
            ui.click(270,640)
            ui.click(510,640)
            exploded=capture("exploded")
            assert "gap=152" in node.log() and exploded!=full
            ui.click(464,173)
            ground=capture("ground")
            assert "Twin camera floor=23 " in node.log() and ground!=exploded
            def pick(x,y,expected):
                start=len(node.log())
                ui.click(x,y)
                actual=node.log()[start:].split("Twin pick=")[-1].splitlines()
                assert actual and actual[0]==expected,(x,y,expected,actual[:1])
            pick(660,510,"23 kind=2")
            pick(476,437,"27 kind=3")
            pick(452,407,"42 kind=6")
            pick(711,318,"124 kind=9")
            assert not sim.commands
            ui.click(373,392)
            assert "Twin pick=31 kind=4" in node.log()
            shop=ui.capture("twin-shop")
            ui.click(257,169)
            ui.click(525,632)
            separated=ui.capture("twin-separated-shop")
            assert region(separated,980,206,235,295)==region(shop,980,206,235,295)
            ui.click(464,173)
            pause(lan,.45)
            ui.click(368,436)
            assert "Twin pick=41 kind=5" in node.log()
            pause(lan,1.2)
            live=ui.capture("twin-camera")
            assert bytes.fromhex("e6edf7") in region(live,986,382,192,128)
            sim.change("loss",41)
            lan.until("source=41 action=21",[node])
            pause(lan,1.3)
            alarm=ui.capture("twin-incident")
            assert bytes.fromhex("ff797c") in region(alarm,356,424,24,24)
            assert region(alarm,986,382,192,128)!=region(live,986,382,192,128)
            sim.change("normal",41)
            for layer in range(1,5):
                ui.click(1100,170)
                assert f"Twin layer={layer}" in node.log()
            ui.click(412,420)
            assert "Twin pick=122 kind=7" in node.log()
            normal=capture("energy")
            sim.change("peak",122)
            lan.until("source=122 action=21",[node])
            pause(lan,1.5)
            heat=capture("peak")
            assert heat!=normal and heat.count(bytes.fromhex("ff797c"))>400
            sim.change("normal",122)
            ui.click(1100,170)
            ui.click(570,367)
            assert "Twin pick=123 kind=8" in node.log()
            light=capture("lighting")
            assert light!=heat and light.count(bytes.fromhex("203045"))>400
            print("PASS visible shop and device picks, camera preview, live fault, energy and lighting")
            ui.click(396,637)
            iso=capture("ortho")
            assert "ortho=1" in node.log() and iso!=ground
            print("PASS live building, orbit, tilt, pan, wheel, explosion, floor and projection")
            ui.click(1222,167)
            ui.capture("twin-layers")
            menu=len(node.log())
            ui.click(1110,527)
            assert "Twin layer=7" in node.log()[menu:]
            ui.click(1222,167)
            keys(lan,node,"tab","down","ret")
            pause(lan,.5)
            assert "Twin layer=1" in node.log()[menu:]
            ui.click(1222,167)
            keys(lan,node,"esc")
            pause(lan,.3)
            ui.click(520,108)
            assert "Twin mode=0" in node.log()
            capture("return")
            ui.click(1190,32)
            lan.until("MallShell logged out",[node])
            start=len(node.log())
            login(lan,node,(root/"accounts.txt").read_text().splitlines()[4],2)
            ui.nav(1)
            ui.click(510,108)
            ui.click(464,173)
            pause(lan,.5)
            public=capture("tenant")
            assert bytes.fromhex("7eb6ff") not in public and public!=ground
            ui.click(368,436)
            ui.click(1100,170)
            ui.click(1100,170)
            ui.click(1222,167)
            ui.capture("twin-tenant-menu")
            ui.click(1110,527)
            public_log=node.log()[start:]
            assert public_log.count("Twin layer=")==2
            print("PASS scoped dropdown, pointer, keyboard, escape and outside dismissal")
            assert "Twin layer=1" in public_log and "Twin layer=0" in public_log
            assert "Twin pick=41" not in public_log and "state device=" not in public_log
            assert node.log().count("Twin allocated bytes=")==1
            assert not sim.commands
            print("PASS floor, zone, door, PA, preserved shop selection, tenant re-login and visibility")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
