"""Run both real demo launchers on snapshots or fresh disposable profiles."""
import os
from pathlib import Path
import subprocess
import tempfile
import time
from accounttest import snapshot
from database import inspect
from incident_test import fault_event
from provision import issue
from scenario import send


def exercise(tmp,source,count):
    root=tmp/"media"
    if source.exists():
        snapshot(source,root)
    else:
        root.mkdir(mode=0o700)
        issue(root,count-1)
    disk=root/"1.raw"
    old=inspect(disk) if disk.exists() else b""
    cmd=["python3","scripts/network.py","--directory",str(root)]
    with (tmp/"launcher.log").open("w") as out:
        p=subprocess.Popen([*cmd,"--workstations",str(count-1),"--headless","--mall"],stdout=out)
        try:
            until=time.monotonic()+110
            while f"Ready with {count} guests" not in (tmp/"launcher.log").read_text():
                if time.monotonic()>until or p.poll() is not None:
                    raise RuntimeError((tmp/"launcher.log").read_text())
                time.sleep(.2)
            send(root,"loss",10)
            time.sleep(2)
            send(root,"restore",10)
            send(root,"forced",11)
            time.sleep(2)
            send(root,"normal",11)
            send(root,"stop",0)
            time.sleep(2)
            send(root,"start",0)
            time.sleep(4)
        finally:
            if p.poll() is None:
                subprocess.run([*cmd,"--stop"],timeout=50,check=True)
            assert p.wait(timeout=10)==0
    rows=inspect(disk)
    assert rows.startswith(old) and rows[24::256].count(18)==115 and not (root/".field").exists()
    log=(Path("build")/os.getenv("ACCEL","auto")/"live-server-1.log").read_text()
    assert fault_event(old,log,10,1) and fault_event(old,log,11,5)
    assert log.count("Gateway challenge sent")>=2 and "Gateway storage failure" not in log
    print(f"PASS {count} guests, scenario controls, simulator restart, preserved {len(old)//256} records and cleanup")


if __name__=="__main__":
    for source,count in ((Path("private"),4),(Path("private-five"),6)):
        with tempfile.TemporaryDirectory() as tmp:
            exercise(Path(tmp),source,count)
