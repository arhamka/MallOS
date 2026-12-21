"""Boot distinct 1080p UEFI images and check physical and logical pointer positions."""
import tempfile
from pathlib import Path
from desktop import desktop, mouse
from gui import LAN, pause, evidence
from image import build
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from pointer import geometry
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def run(root):
    issue(root,3)
    prepare(root,rows=facilities())
    for name in ("server","workstation"):
        build(name,root/(name+".img"),"1920x1080")
    with desktop(root,"2160x1260"), LAN(root,145,"hd-") as lan:
        def capture(node,name):
            pause(lan,.6)
            png=evidence/(name+".png")
            png.unlink(missing_ok=True)
            node.monitor(f"screendump {png} -f png")
            while not png.exists() or not png.read_bytes().endswith(b"IEND\xaeB\x60\x82"):
                lan.pump()
            data=png.read_bytes()
            dims=tuple(int.from_bytes(data[i:i+4],"big") for i in (16,20))
            assert dims==(1920,1080),dims
        core=lan.add(root/"server.img")
        lan.until("Core listening")
        with Simulator(root,.25):
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            node=lan.add(root/"workstation.img")
            lan.until("MallShell secure",[node])
            capture(node,"hd-login")
            login(lan,node,(root/"accounts.txt").read_text().splitlines()[0])
            capture(node,"hd-dashboard")
            capture(core,"hd-core")
            ui=Screen(lan,node)
            assert geometry(ui.win)==(1920,1080)
            ui.nav(1)
            ui.click(510,107)
            lan.until("Twin geometry floors=4",[node])
            ui.click(460,168)
            pause(lan,.6)
            ui.click(368,436)
            lan.until("Twin pick=41 kind=5",[node])
            capture(node,"hd-twin")
            mouse("key","ctrl+alt+f")
            pause(lan,.7)
            assert geometry(ui.win)==(2160,1260)
            mouse("key","ctrl+alt+f")
            pause(lan,.7)
            ui.click(1192,33)
            lan.until("MallShell logged out",[node])
            print("PASS native 1920x1080 Core, login, dashboard, twin, camera picking, fullscreen toggle and logout")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
