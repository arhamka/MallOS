"""Drive actual GTK window-manager closes and check the live guest audit trail."""
from contextlib import contextmanager
import os
from pathlib import Path
import re
import subprocess
import tempfile
import time

from accounttest import snapshot, submit
from database import inspect
from incident_test import fault_event
from desktop import desktop, mouse
from provision import issue
from scenario import send


class Deployment:
    def __init__(self, root, stations):
        self.root = root
        self.media = root/"media"
        self.n = stations
        self.suffix = "-five" if stations == 5 else ""
        self.make = ["make", "-s", ("FIVE_DIR=" if stations == 5 else "MALL_DIR=")+str(self.media)]
        source = Path("private"+self.suffix)
        if source.exists():
            snapshot(source, self.media)
        else:
            self.media.mkdir(mode=0o700)
            issue(self.media, stations)
        self.output = root/"launcher.log"
        self.disk = self.media/"1.raw"
        self.prefix = inspect(self.disk) if self.disk.exists() else b""
        self.pids = {}
        self.serial = {}

    def pump(self):
        # The real launcher owns the relay. Let it run during GTK input.
        if self.proc.poll() is not None:
            raise RuntimeError(self.output.read_text()[-1200:])
        time.sleep(.03)

    def wait(self, condition, seconds=45):
        end = time.monotonic()+seconds
        while not condition():
            self.pump()
            if time.monotonic() >= end:
                raise TimeoutError(self.output.read_text()[-500:])

    def log(self, i):
        data = self.serial[i].read_text(errors="replace")
        assert "PANIC" not in data and "Gateway storage failure" not in data
        return data

    def marker(self, i, text, offset=0):
        try:
            self.wait(lambda: text in self.log(i)[offset:])
        except TimeoutError as exc:
            raise AssertionError((i,text,self.log(i)[-900:])) from exc

    def window(self, i):
        name = "server" if i == 1 else "workstation"
        win = mouse("search","--onlyvisible","--name",f"MallOS-{name}-{i}([^0-9]|$)")
        pid = mouse("getwindowpid",win)
        children = Path(f"/proc/{self.proc.pid}/task/{self.proc.pid}/children").read_text().split()
        assert pid in children
        if i in self.pids:
            assert self.pids[i] == pid
        else:
            self.pids[i] = pid
            args = Path(f"/proc/{pid}/cmdline").read_bytes().decode().split("\0")
            assert args[args.index("-accel")+1] == os.environ["ACCEL"]
            self.serial[i] = Path(args[args.index("-serial")+1].removeprefix("file:"))
        return win

    def monitor(self, i, line):
        # Only the selected test VM's existing stdio HMP pipe.
        self.window(i)
        with open(f"/proc/{self.pids[i]}/fd/0","wb",buffering=0) as pipe:
            pipe.write((line+"\n").encode())

    def capture(self, i, name):
        png = self.root/(name+".png")
        self.monitor(i, f"screendump {png} -f png")
        self.wait(lambda: png.exists() and png.read_bytes().endswith(b"IEND\xaeB\x60\x82"))
        out = Path("build/evidence")/os.environ["ACCEL"]
        out.mkdir(exist_ok=True,parents=True)
        (out/f"lifecycle-{self.n}-{name}.png").write_bytes(png.read_bytes())

    def login(self, i):
        account = (self.media/"accounts.txt").read_text().splitlines()[i-2]
        submit(self,self.window(i),*account.split())
        self.marker(i,"MallShell plan synced")
        assert f"MallShell authenticated role={i-1}" in self.log(i)
        assert f"NET IPv4 10.77.0.{i}/24" in self.log(i)
        assert f"mac=0x52:0x54:0x0:0x4d:0x34:0x{i:x} " in self.log(i)

    def close(self, i):
        win = self.window(i)
        mouse("windowactivate","--sync",win,"key","alt+F4")
        if i == 1:
            self.check_exit()
            return
        self.wait(lambda: not Path("/proc",self.pids[i]).exists())
        del self.pids[i]
        for other in self.pids:
            self.window(other)

    def restart(self, i):
        serial = self.serial[i]
        inode = (self.media/f"{i}.raw").stat().st_ino
        bundle = (self.media/f"{i}.node").read_bytes()
        args = [*self.make,"restart-workstation"+self.suffix,f"WS={i}"]
        subprocess.run(args,check=True,timeout=12)
        duplicate = subprocess.run(args,timeout=12,capture_output=True)
        assert duplicate.returncode and b"already running" in duplicate.stderr
        self.wait(lambda: serial.exists() and "MallShell secure" in self.log(i))
        self.login(i)
        assert (self.media/f"{i}.raw").stat().st_ino==inode
        assert (self.media/f"{i}.node").read_bytes()==bundle

    def check_exit(self):
        assert self.proc.wait(timeout=35)==0,self.output.read_text()[-1500:]
        assert all(not Path("/proc",pid).exists() for pid in self.pids.values())
        assert not self.serial[1].parent.exists()
        assert not any((self.media/name).exists() for name in (".stop",".field",".stations"))
        self.pids.clear()
        rows = inspect(self.disk)
        assert rows.startswith(self.prefix) and len(rows)>len(self.prefix)
        self.prefix = rows

    @contextmanager
    def run(self):
        with self.output.open("w") as out:
            self.proc = subprocess.Popen(["python3","scripts/network.py","--mall","--directory",
                str(self.media),"--workstations",str(self.n)],stdout=out,stderr=out)
            try:
                self.wait(lambda: f"Ready with {self.n+1} guests" in self.output.read_text(),100)
                for i in range(1,self.n+2):
                    self.window(i)
                yield
            finally:
                if self.proc.poll() is None:
                    self.proc.terminate()
                    self.proc.wait(timeout=45)


def exercise(g):
    with g.run():
        g.login(2)
        g.login(3)
        g.marker(1,f"online={g.n} sessions=2 stale=0")
        start = len(g.log(1))
        g.close(2)
        g.marker(1,"Core stale node=2",start)
        g.marker(1,"Core offline node=2",start)
        g.marker(1,f"online={g.n-1} sessions=1 stale=0",start)
        g.capture(1,"offline")
        for action,i in (("loss",10),("forced",11)):
            before = len(g.log(1))
            send(g.media,action,i)
            def event():
                return fault_event(g.prefix,g.log(1)[before:],i,1 if i==10 else 5)
            g.wait(event)
            g.marker(3,event())
        assert "MallShell offline" not in g.log(3)
        start = len(g.log(1))
        g.restart(2)
        g.marker(2,"bits=5")
        g.marker(1,f"online={g.n} sessions=2 stale=0",start)
        g.capture(1,"recovered")
        print("PASS GTK station close, stale, offline, surviving session, telemetry and restart",flush=True)
        start = len(g.log(1))
        for i in range(g.n+1,1,-1):
            g.close(i)
        g.marker(1,"online=0 sessions=0 stale=0",start)
        samples = [int(v) for v in re.findall(r"Field reports=(\d+) ",g.log(1)[start:])]
        assert len(samples)>1 and samples[-1]>samples[0]
        g.restart(3)
        g.marker(3,"bits=5")
        g.monitor(1,"set_link nic off")
        g.marker(3,"MallShell offline")
        time.sleep(.4)
        g.capture(3,"link-down")
        g.monitor(1,"set_link nic on")
        g.wait(lambda: g.log(3).count("MallShell secure")>=2)
        time.sleep(.4)
        g.capture(3,"link-restored")
        g.close(1)
    with g.run():
        assert "MallDB replay records=" in g.log(1)
        subprocess.run([*g.make,"stop"+g.suffix],timeout=50,check=True)
        g.check_exit()
    print(f"PASS {g.n+1} guests, zero peers, link recovery, GTK Core close, audit replay, stop and cleanup")


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    if os.getenv("ACCEL","auto") in ("","auto"):
        os.environ["ACCEL"] = "kvm" if os.access("/dev/kvm",os.R_OK | os.W_OK) else "tcg"
    for n in (3,5):
        with tempfile.TemporaryDirectory() as tmp, desktop(Path(tmp)):
            exercise(Deployment(Path(tmp),n))
