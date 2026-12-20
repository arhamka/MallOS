"""Stop one of two concurrent isolated deployments. Needs RAM for ten VMs."""
from contextlib import contextmanager
from pathlib import Path
import subprocess
import tempfile
import time

from database import inspect
from provision import issue
from scenario import send


def children(pid):
    return set(Path(f"/proc/{pid}/task/{pid}/children").read_text().split())


@contextmanager
def deployment(n):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        issue(root,n)
        log = root/"launcher.log"
        with log.open("w") as out:
            proc = subprocess.Popen(["python3","scripts/network.py","--mall","--headless",
                "--directory",tmp,"--workstations",str(n)],stdout=out,stderr=out)
            try:
                deadline = time.monotonic()+105
                while f"Ready with {n+1} guests" not in log.read_text():
                    assert proc.poll() is None and time.monotonic()<deadline,log.read_text()[-500:]
                    time.sleep(.1)
                pids = children(proc.pid)
                assert len(pids)==n+1
                yield root,proc,pids
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(timeout=45)


def stop(root,proc,pids):
    option,target = ("MALL_DIR","stop") if len(pids)==4 else ("FIVE_DIR","stop-five")
    subprocess.run(["make","-s",f"{option}={root}",target],timeout=50,check=True)
    assert proc.wait(timeout=10)==0
    assert not any(Path("/proc",pid).exists() for pid in pids)
    assert not any((root/name).exists() for name in (".stop",".field",".stations"))
    return inspect(root/"1.raw")


with deployment(3) as small, deployment(5) as large:
    stop(*small)
    root,proc,pids = large
    assert proc.poll() is None and children(proc.pid)==pids
    send(root,"forced",11)
    time.sleep(3)
    assert proc.poll() is None and children(proc.pid)==pids
    rows = stop(*large)
    assert any(rows[i+24]==21 and rows[i+36]==11 and rows[i+83]==5 for i in range(0,len(rows),256))
    print("PASS ten VMs, independent group shutdown, surviving simulator, committed door fault and cleanup")
