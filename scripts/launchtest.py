"""Exercise the production launcher, its lock and its shutdown protocol."""
from pathlib import Path
import subprocess
import tempfile
import time
from database import inspect
from provision import issue


def exercise(root):
    issue(root)
    cmd = ["python3","scripts/network.py","--directory",str(root),"--headless"]
    for attempt in range(2):
        with (root/"launch.log").open("w") as out:
            p = subprocess.Popen(cmd,stdout=out)
            try:
                deadline = time.monotonic()+100
                while "Ready with 4 guests" not in (root/"launch.log").read_text():
                    if p.poll() is not None or time.monotonic()>deadline:
                        raise RuntimeError((root/"launch.log").read_text())
                    time.sleep(.1)
                children = Path(f"/proc/{p.pid}/task/{p.pid}/children").read_text().split()
                assert len(children)==4
                conflict = subprocess.run(cmd,capture_output=True,timeout=5)
                assert conflict.returncode and b"already running" in conflict.stderr
                subprocess.run(cmd+["--stop"],check=True,timeout=50)
                assert p.wait(timeout=5)==0
                assert not any(Path("/proc",child).exists() for child in children)
            finally:
                if p.poll() is None:
                    p.terminate()
                    p.wait(timeout=45)
        rows = inspect(root/"1.raw")
        if attempt:
            assert len(rows)>len(prior) and rows.startswith(prior)
        prior = rows
        assert len({(root/f"{i}.raw").stat().st_ino for i in range(1,5)})==4
    print("PASS four-guest launcher, lock, stop, cleanup and persistent reboot")


with tempfile.TemporaryDirectory() as tmp:
    exercise(Path(tmp))
