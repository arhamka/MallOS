"""Check the guest GTK window on the active X server without injecting desktop input."""
from pathlib import Path
import tempfile

from desktop import mouse
from gui import LAN, shot
from provision import issue
from qemu import GTK


def run(root):
    issue(root,3)
    with LAN(root,65,"display-host-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        lan.display=GTK
        node=lan.add("workstation.img")
        lan.until("MallShell secure",[node])
        windows=mouse("search","--onlyvisible","--pid",node.vm.pid).splitlines()
        assert any("MallOS-workstation-2" in mouse("getwindowname",w) for w in windows)
        pixels=shot(lan,node,"host-gtk-login")
        assert len(set(pixels))>100
        print("PASS mapped QEMU GTK workstation window, secure login and guest framebuffer")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp))
