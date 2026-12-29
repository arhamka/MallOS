"""Exercise password rotation and graphical acceptance on disposable profile copies."""
import argparse
from contextlib import ExitStack
import hashlib
import os
from pathlib import Path
import secrets
import shutil
import struct
import subprocess
import tempfile

from desktop import desktop, mouse
from gui import color, count, pause, region, shot
from lan import LAN
from network import lock
from provision import (ACCOUNT, HEADER, NAMES, issue, read_handout, verifier,
                       write_secret)
from qemu import GTK
from update_accounts import (PENDING, check_accounts, database_rows, prepare,
                             private_directory, records, update)


def fingerprint(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").digest()


def immutable(root):
    return {p.name:fingerprint(p) for p in root.iterdir()
            if p.name not in ("1.raw","accounts.bin","accounts.txt")}


def snapshot(src, dest):
    private_directory(src)
    with ExitStack() as stack:
        fd = os.open(src,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
        stack.callback(os.close,fd)
        assert lock(fd), "Profile is running"
        assert not (src/".pending-accounts").exists()
        dest.mkdir(mode=0o700)
        for path in src.iterdir():
            if path.suffix in (".node",".raw") or path.name in ("accounts.bin","accounts.txt"):
                assert path.is_file() and not path.is_symlink()
                if path.suffix==".raw":
                    # A six-guest snapshot otherwise dirties ~770 MiB of
                    # empty sectors immediately before measuring flush time.
                    subprocess.run(["cp","--sparse=always","--reflink=never","--",path,dest/path.name],
                                   check=True,timeout=60)
                    assert fingerprint(path)==fingerprint(dest/path.name)
                else:
                    shutil.copy(path,dest/path.name)


def submit(lan,win,name,password):
    # The window manager can briefly drop _NET_ACTIVE_WINDOW as guests exit.
    # Raise the exact client and verify X input focus directly before typing.
    mouse("windowraise",win,"windowfocus","--sync",win)
    assert mouse("getwindowfocus")==win
    mouse("key","Escape")
    pause(lan,.12)
    for y,text in ((280,name),(370,password)):
        mouse("mousemove","--window",win,810,y)
        pause(lan,.1)
        mouse("click",1)
        subprocess.run(["xdotool","type","--delay","65","--file","-"],input=text,
                       text=True,timeout=8,check=True)
        pause(lan,.1)
    mouse("mousemove","--window",win,810,450)
    pause(lan,.1)
    mouse("click",1)


def graphical(media,stations,previous):
    entries = read_handout(media/"accounts.txt")
    prefix = f"accounts-{stations+1}-"
    with tempfile.TemporaryDirectory(dir="build") as tmp, LAN(Path(tmp),180,prefix,media) as lan:
        server = lan.add("server.img")
        lan.until("Core listening")
        lan.display = GTK
        nodes = [lan.add("workstation.img") for _ in range(stations)]
        lan.until("MallShell secure",nodes)
        for i,name in enumerate(NAMES[:5]):
            node = nodes[i%stations]
            win = mouse("search","--onlyvisible","--name",f"MallOS-workstation-{node.id}")
            assert mouse("getwindowpid",win)==str(node.vm.pid)
            attempt = i//stations+1
            bad = previous[name] if previous[name]!=entries[name] else secrets.token_hex(8)
            submit(lan,win,name,bad)
            count(lan,node,"Login rejected",attempt)
            denied = shot(lan,node,prefix+name+"-denied")
            assert bytes.fromhex("ffb340") in region(denied,675,492,390,29)
            assert node.log().count("MallShell authenticated")==attempt-1
            submit(lan,win,name,entries[name])
            count(lan,node,"MallShell synchronized",attempt)
            assert f"MallShell authenticated role={i+1}" in node.log()
            color(shot(lan,node,prefix+name+"-ok"),18,152,"60afff")
            if i+stations<5:
                mouse("key","Escape")
                count(lan,node,"MallShell logged out",attempt)
                pause(lan,.2)
        lan.until(f"online={stations} sessions={stations} stale=0",[server])
    rows = database_rows(media/"1.raw")
    check_accounts(rows,(media/"accounts.bin").read_bytes())
    attempts = [(row[24],row[36],row[40]) for row in records(rows) if row[24] in (8,9)]
    assert attempts[-10:]==[(action,i,result) for i in range(1,6)
                            for action,result in ((9,7),(8,0))]
    print(f"PASS {stations+1} VMs, five graphical denials and five authenticated roles, "
          f"{stations} concurrent sessions, matching audit records",flush=True)


def expect_refusal(fn):
    try:
        fn()
    except ValueError:
        return
    raise AssertionError("Unsafe input accepted")


def publication(tmp,credentials,wanted):
    # A malformed second profile must leave the first one unpublished.
    root = tmp/"unbooted"
    root.mkdir(mode=0o700)
    issue(root)
    other = tmp/"incomplete"
    other.mkdir(mode=0o700)
    initial = fingerprint(root/"accounts.bin")
    expect_refusal(lambda: update([root,other],credentials))
    assert fingerprint(root/"accounts.bin")==initial
    # Simulate interruption after the first of two file replacements.
    pending = root/PENDING
    pending.mkdir(mode=0o700)
    assert prepare(root,pending,wanted)
    os.replace(pending/"accounts.bin",root/"accounts.bin")
    refused = subprocess.run(["python3","scripts/network.py","--directory",str(root),"--headless"],
                             capture_output=True,timeout=5)
    assert refused.returncode and b"Incomplete account publication" in refused.stderr
    update([root],credentials)
    assert not pending.exists() and all(read_handout(root/"accounts.txt")[k]==v
                                        for k,v in wanted.items())
    print("PASS batch preparation failure, launch guard and interrupted publication recovery",flush=True)


def run(tmp,credentials,profiles):
    if credentials is None:
        credentials = tmp/"requested"
        write_secret(credentials,b"".join(f"{n} {secrets.token_hex(6)}\n".encode() for n in NAMES[:5]))
    wanted = read_handout(credentials,NAMES[:5])
    publication(tmp,credentials,wanted)
    broken = tmp/"invalid"
    for i,data in enumerate((b"",credentials.read_bytes()*2,credentials.read_bytes())):
        path = broken.with_suffix(f".{i}")
        write_secret(path,data)
        if i==2:
            path.chmod(0o644)
        expect_refusal(lambda: read_handout(path,NAMES[:5]))
    roots = [tmp/"four",tmp/"six"]
    if profiles:
        for source,path in zip(profiles,roots,strict=True):
            snapshot(source,path)
    else:
        for root,n in zip(roots,(3,5)):
            root.mkdir(mode=0o700)
            issue(root,n)
            with LAN(root,50,"seed-") as lan:
                lan.add("server.img")
                lan.until("Core listening")
    old = [read_handout(root/"accounts.txt") for root in roots]
    original = [immutable(root) for root in roots]
    prefixes = [database_rows(root/"1.raw") if (root/"1.raw").exists() else b"" for root in roots]
    fd = os.open(roots[1],os.O_RDONLY|os.O_DIRECTORY)
    try:
        assert lock(fd)
        expect_refusal(lambda: update(roots,credentials))
    finally:
        os.close(fd)
    update(roots,credentials)
    hashes = [fingerprint(r/"accounts.bin") for r in roots]
    update(roots,credentials)
    salts = set()
    for i,root in enumerate(roots):
        assert immutable(root)==original[i] and fingerprint(root/"accounts.bin")==hashes[i]
        if prefixes[i]:
            assert database_rows(root/"1.raw").startswith(prefixes[i])
        entries = read_handout(root/"accounts.txt")
        assert entries==old[i]|wanted
        blob = (root/"accounts.bin").read_bytes()
        for j,name in enumerate(NAMES):
            _,salt,digest,*rest = ACCOUNT.unpack_from(blob,HEADER.size+j*ACCOUNT.size)
            assert salt not in salts and digest==verifier(entries[name],salt)
            salts.add(salt)
            assert rest[2]==int(j!=5)
    print("PASS private input, exclusion, idempotence, unique salts, preserved history and identities",flush=True)
    for i,root in enumerate(roots):
        graphical(root,3+2*i,old[i])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--credentials",type=Path)
    parser.add_argument("--profiles",type=Path,nargs=2)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir="build") as tmp, desktop(Path(tmp)):
        os.environ["POINTER"] = "absolute"
        run(Path(tmp),args.credentials,args.profiles)
