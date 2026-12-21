"""Measure GTK input to visible page title, including QEMU monitor capture."""
from pathlib import Path
from statistics import median
import re
import tempfile
import time

from desktop import desktop, mouse
from gui import LAN, pause, region, shot
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def heading(frame):
    return region(frame, 232, 88, 240, 39)


def observe(lan, node):
    path = lan.root / "sample.ppm"
    node.monitor(f"screendump {path}")
    while not path.exists() or path.stat().st_size < 1280*720*3+16:
        lan.pump()
    header, dims, maximum, data = path.read_bytes().split(b"\n", 3)
    path.unlink()
    assert (header, dims, maximum) == (b"P6", b"1280 720", b"255")
    assert len(data) == 1280*720*3
    return heading(data)


def run(root):
    issue(root, 3)
    prepare(root, rows=facilities())
    with desktop(root), LAN(root, 120, "display-") as lan:
        core = lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root, .25):
            lan.until("device=139 event=20 health=1", [core])
            lan.display = GTK
            start = time.monotonic()
            node = lan.add("workstation.img")
            lan.until("MallShell secure", [node])
            print(f"Station launch to secure {time.monotonic()-start:.3f}s")
            shot(lan, node, "display-login")
            login(lan, node, (root/"accounts.txt").read_text().splitlines()[0])
            ui = Screen(lan, node)
            titles = []
            for page in (0, 1):
                ui.nav(page)
                titles.append(heading(shot(lan, node, f"display-page-{page}")))
            assert titles[0] != titles[1]
            samples = []
            for page in [0, 1]*6:
                mouse("mousemove", "--window", ui.win, 90, 150+55*page)
                pause(lan, .15)
                assert observe(lan, node) == titles[1-page]
                start = time.monotonic()
                mouse("mousedown", 1)
                mouse("mouseup", 1)
                while observe(lan, node) != titles[page]:
                    lan.pump()
                    assert time.monotonic()-start < 3, "page title did not settle"
                samples.append(round(1000*(time.monotonic()-start), 1))
            pause(lan, 1)
            services = re.findall("SERVICES [^\r\n]+", node.log())
            assert services and all("dropped=0 " in line for line in services)
            print(services[-1])
            print(f"PASS input to visible title ms {samples}, median {median(samples):.1f}")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        run(Path(directory))
