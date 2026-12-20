"""Exercise both persistent launch sizes on private, disposable media."""
from pathlib import Path
import subprocess
import tempfile
import time
import os
from database import inspect
from provision import issue
from cryptography import x509
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat
from cryptography.hazmat.primitives.asymmetric import ec
from hashlib import sha256
import struct
import argparse


def credentials(root, count):
    # Check the issued certificate against the node key and its peer's pins.
    ca = x509.load_der_x509_certificate((root/"ca.der").read_bytes())
    keys = set()
    pins = set()
    server = (root/"1.node").read_bytes()
    for i in range(1,count+1):
        bundle = root/f"{i}.node"
        assert not bundle.stat().st_mode & 0o077
        data = bundle.read_bytes()
        magic,node,_,length,_,_,scalar,leaf = struct.unpack_from("<4sIII128s65s32s1024s",data)
        assert (magic,node)==(b"MC01",i)
        cert = x509.load_der_x509_certificate(leaf[:length])
        ca.public_key().verify(cert.signature,cert.tbs_certificate_bytes,
                               ec.ECDSA(cert.signature_hash_algorithm))
        key = ec.derive_private_key(int.from_bytes(scalar,"big"),ec.SECP256R1())
        assert cert.public_key().public_numbers() == key.public_key().public_numbers()
        keys.add(cert.public_key().public_bytes(Encoding.X962,PublicFormat.UncompressedPoint))
        pin = sha256(leaf[:length]).digest()
        pins.add(pin)
        assert server[-1024:][(i-1)*32:i*32] == pin
        assert data[-1024:-992] == server[-1024:-992]
    assert len(keys)==len(pins)==count


def guests(pid):
    children = Path(f"/proc/{pid}/task/{pid}/children").read_text().split()
    ids = []
    for child in children:
        exe = Path(f"/proc/{child}/exe").resolve().name
        if exe.startswith("qemu-system-"):
            ids.append(child)
        else:
            ids.extend(guests(child))
    return ids


def sign_in(root):
    from desktop import mouse, host_pointer
    rows = (root/"accounts.txt").read_text().splitlines()
    for i,row in enumerate(rows[:5],2):
        win = mouse("search","--onlyvisible","--name",f"MallOS-workstation-{i}").splitlines()
        assert len(win)==1
        mouse("windowactivate","--sync",win[0])
        for y,text in zip((280,370),row.split(),strict=True):
            mouse("mousemove","--window",win[0],810,y)
            time.sleep(.1)
            mouse("click",1)
            assert not host_pointer()[2]
            subprocess.run(["xdotool","type","--delay","65","--file","-"],
                           input=text,text=True,timeout=5,check=True)
        mouse("mousemove","--window",win[0],810,450)
        time.sleep(.1)
        mouse("click",1)
    time.sleep(5)


def exercise(root, count, gtk=False):
    if count==4:
        root.mkdir(mode=0o700)
        issue(root)
        cmd = ["python3","scripts/network.py","--directory",str(root),"--headless"]
        stop = cmd+["--stop"]
    else:
        make = ["make","-s",f"FIVE_DIR={root}"]
        subprocess.run(make+["provision-five"],check=True,timeout=20)
        cmd,stop = make+["network-five" if gtk else "headless-five"],make+["stop-five"]
    credentials(root,count)
    for attempt in range(1 if gtk else 2):
        with (root/"launch.log").open("w") as out:
            p = subprocess.Popen(cmd,stdout=out)
            try:
                deadline = time.monotonic()+100
                while f"Ready with {count} guests" not in (root/"launch.log").read_text():
                    if p.poll() is not None or time.monotonic()>deadline:
                        raise RuntimeError((root/"launch.log").read_text())
                    time.sleep(.1)
                children = guests(p.pid)
                assert len(children)==count
                conflict = subprocess.run(cmd,capture_output=True,timeout=10)
                assert conflict.returncode and b"already running" in conflict.stderr
                if gtk:
                    sign_in(root)
                subprocess.run(stop,check=True,timeout=50)
                assert p.wait(timeout=5)==0
                assert not any(Path("/proc",child).exists() for child in children)
            finally:
                if p.poll() is None:
                    subprocess.run(stop,timeout=50)
                    p.wait(timeout=45)
        rows = inspect(root/"1.raw")
        if attempt:
            assert len(rows)>len(prior) and rows.startswith(prior)
        prior = rows
        assert len({(root/f"{i}.raw").stat().st_ino for i in range(1,count+1)})==count
        reports = Path("build")/os.getenv("ACCEL","auto")
        for i in range(1,count+1):
            role = "server" if i==1 else "workstation"
            log = (reports/f"live-{role}-{i}.log").read_text()
            assert f"NET IPv4 10.77.0.{i}/24" in log
            assert f"mac=0x52:0x54:0x0:0x4d:0x34:0x{i:x} " in log
            assert ("Core listening" if i==1 else "MallShell secure") in log
            if gtk and i==1:
                assert "secure=5 enrolled=5 online=5 sessions=5 stale=0 success=5 failures=0" in log
            elif gtk:
                assert "INPUT VMMouse absolute" in log
                assert f"MallShell authenticated role={i-1}" in log and "MallShell synchronized" in log
    if gtk:
        print("PASS make network-five, six GTK windows, five simultaneous roles and stop-five")
        return
    print(f"PASS {count} guests, distinct keys, pins, MACs, IPs, disks, lock, stop and reboot",flush=True)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--gtk",action="store_true",help="Drive all five workstations on a private X server")
with tempfile.TemporaryDirectory() as tmp:
    if parser.parse_args().gtk:
        from desktop import desktop
        with desktop(Path(tmp)):
            os.environ["POINTER"] = "absolute"
            exercise(Path(tmp)/"six",6,gtk=True)
    else:
        for count in (4,6):
            exercise(Path(tmp)/str(count),count)
