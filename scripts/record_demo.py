"""Capture real post-login QEMU frames on a private test display."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import threading
import time

from desktop import desktop
from gui import LAN, pause
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator

FPS = 10
HEADER = b"P6\n1280 720\n255\n"
SIZE = 1280 * 720 * 3
FFMPEG = os.getenv("FFMPEG", "ffmpeg")


def capture(node, directory, writer, done, report):
    """No keyboard input or monitor operations may overlap this loop."""
    path = directory/"capture.ppm"
    start = time.monotonic()
    times = []
    frames = set()
    while not done.is_set():
        node.monitor(f"screendump {path}")
        deadline = time.monotonic()+2
        while not path.exists() or path.stat().st_size < len(HEADER)+SIZE:
            if time.monotonic() > deadline:
                raise TimeoutError("QEMU framebuffer capture")
            time.sleep(.002)
        times.append(round(time.monotonic()-start,4))
        data = path.read_bytes()
        path.unlink()
        if not data.startswith(HEADER) or len(data)!=len(HEADER)+SIZE:
            raise ValueError("Unexpected QEMU display size")
        pixels = memoryview(data)[len(HEADER):]
        frames.add(hashlib.sha256(pixels).digest())
        writer.write(pixels)
        done.wait(max(0,start+len(times)/FPS-time.monotonic()))
    report.update(timestamps=times,distinct=len(frames),elapsed=time.monotonic()-start)


def show(lan, ui, sim, chapters):
    start = time.monotonic()
    def chapter(title):
        chapters.append([round(time.monotonic()-start,2),title])
    chapter("Administrator dashboard")
    pause(lan,2)
    chapter("Floor plan")
    ui.nav(1)
    pause(lan,1.6)
    chapter("Digital twin")
    ui.click(510,108)
    lan.until("Twin geometry floors=4",[ui.node])
    pause(lan,1.5)
    chapter("Exploded floors and 360 degree orbit")
    ui.click(517,637)
    pause(lan,1)
    ui.click(673,106)
    lan.until("Orbit end frames=",[ui.node])
    pause(lan,.7)
    chapter("Ground floor and shop")
    ui.click(465,165)
    pause(lan,.7)
    ui.click(373,392)
    lan.until("Twin pick=31 kind=4",[ui.node])
    pause(lan,1.8)
    chapter("Synthetic camera and signal loss")
    ui.click(368,436)
    lan.until("Twin pick=41 kind=5",[ui.node])
    pause(lan,2)
    sim.change("loss",41)
    lan.until("source=41 action=21",[ui.node])
    pause(lan,2)
    sim.change("normal",41)
    pause(lan,2)
    chapter("Demand and lighting")
    ui.click(1222,165)
    pause(lan,.8)
    ui.click(1100,398)
    lan.until("Twin layer=4",[ui.node])
    sim.change("peak",122)
    lan.until("source=122 action=21",[ui.node])
    pause(lan,2)
    sim.change("normal",122)
    ui.click(1100,170)
    lan.until("Twin layer=5",[ui.node])
    pause(lan,2)
    for page,title in ((2,"CCTV"),(3,"Staff doors"),(6,"Energy"),(7,"Lighting"),
                       (8,"PA zones"),(10,"Reports"),(11,"Administration")):
        chapter(title)
        ui.nav(page)
        pause(lan,2)
    if sim.commands:
        raise RuntimeError("Unexpected device command")


def clean_video(raw, destination, frames):
    """Drop container metadata and H.264 encoder details without re-encoding."""
    base = [FFMPEG, "-hide_banner", "-loglevel", "error", "-xerror", "-i"]
    subprocess.run([*base, str(raw), "-map", "0:v:0", "-c", "copy",
                    "-map_metadata", "-1", "-fflags", "+bitexact", "-metadata:s:v", "encoder=",
                    "-bsf:v", "filter_units=remove_types=6", "-movflags", "+faststart",
                    str(destination)], check=True, timeout=90)

    def decoded(path):
        rows = subprocess.check_output([*base, str(path), "-f", "framemd5", "-"],
                                       timeout=90).splitlines()
        return [row for row in rows if not row.startswith(b"#")]

    before = decoded(raw)
    if len(before) != frames or decoded(destination) != before:
        raise ValueError("Media cleanup changed decoded frames")


def run(root, output):
    from concurrent.futures import ThreadPoolExecutor
    issue(root,3,idle=600)
    prepare(root,rows=facilities())
    report = dict(accelerator=os.environ["ACCEL"],fps=FPS,chapters=[])
    temp = root/"mallos.mp4"
    with desktop(root), LAN(root,200,"record-") as lan:
        core = lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1",[core])
            lan.display = GTK
            node = lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,(root/"accounts.txt").read_text().splitlines()[0])
            ui = Screen(lan,node)
            ui.nav(0)
            pause(lan,1)
            done = threading.Event()
            args = [FFMPEG,"-loglevel","error","-f","rawvideo","-pixel_format","rgb24",
                    "-video_size","1280x720","-framerate",str(FPS),"-i","pipe:0","-an",
                    "-c:v","libx264","-threads","2","-preset","veryfast","-crf","15",
                    "-pix_fmt","yuv420p","-movflags","+faststart",str(temp)]
            with subprocess.Popen(args,stdin=subprocess.PIPE) as encoder, ThreadPoolExecutor(1) as worker:
                task = worker.submit(capture,node,root,encoder.stdin,done,report)
                try:
                    show(lan,ui,sim,report["chapters"])
                finally:
                    done.set()
                    task.result(timeout=10)
                encoder.stdin.close()
                if encoder.wait(timeout=20):
                    raise RuntimeError("Video encoder failed")
            node.log()
    frames = len(report["timestamps"])
    if report["distinct"]<70 or abs(frames/FPS-report["elapsed"])>.3:
        raise RuntimeError("Insufficient frames or sampling rate")
    result = subprocess.run([FFMPEG,"-loglevel","error","-xerror","-i",str(temp),
                             "-progress","pipe:1","-f","null","-"],capture_output=True,
                            text=True,check=True,timeout=90)
    decoded = [int(s[6:]) for s in result.stdout.splitlines() if s.startswith("frame=")]
    if not decoded or decoded[-1]!=frames:
        raise RuntimeError("Decoded frame count differs from captured frames")
    output.mkdir(exist_ok=True,parents=True)
    cleaned = root/"reviewed.mp4"
    clean_video(temp, cleaned, frames)
    (output/"MallOS.mp4").write_bytes(cleaned.read_bytes())
    (output/"recording.json").write_text(json.dumps(report,indent=2)+"\n")
    print("PASS recorded and decoded",frames,"frames,",report["distinct"],"distinct inputs")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        run(Path(tmp),Path("build/recording"))
