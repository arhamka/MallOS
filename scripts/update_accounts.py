"""Apply private development passwords to stopped deployments through MallOS."""
import argparse
from contextlib import ExitStack
import hmac
import os
from pathlib import Path
import secrets
import shutil
import struct
import tempfile

from auth import fixture
from database import inspect
from lan import LAN
from mallfs import size
from network import lock, private_file
from provision import ACCOUNT, HEADER, NAMES, handout, read_handout, verifier, write_secret

PENDING = ".pending-accounts"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def private_directory(root):
    require(root.is_dir() and not root.is_symlink() and root.stat().st_uid == os.getuid()
            and not root.stat().st_mode & 0o077, f"Expected a private directory at {root}")


def database_rows(disk):
    private_file(disk)
    require(disk.stat().st_size == size(), "Unexpected data volume size")
    with disk.open("rb") as f:
        f.seek(512)
        require(not any(f.read(512)), "Pending MallFS journal. Recover before rotating credentials")
    return inspect(disk)


def records(rows):
    for off in range(0,len(rows),256):
        yield rows[off:off+256]


def check_accounts(rows, bootstrap):
    latest = {}
    for row in records(rows):
        action,_,_,target = struct.unpack_from("<4I",row,24)
        if action == 2:
            latest[target] = row[48:128]
    for i in range(6):
        offset = HEADER.size+i*ACCOUNT.size
        require(latest.get(i+1)==bootstrap[offset:offset+80], "Account and bootstrap disagree")


def rotate(root, stage, old, new, password):
    disk = root/"1.raw"
    before = database_rows(disk)
    check_accounts(before,old)
    # Only the server copy receives the batch. The enrolled station receives
    # the old operator credential, never the new passwords or server hashes.
    batch = bytearray(b"MPW1")
    for i in range(5):
        off = HEADER.size+i*ACCOUNT.size
        batch += old[off:off+32]+old[off+48:off+80]+new[off+32:off+80]
    with tempfile.TemporaryDirectory(dir=root) as tmp:
        work = Path(tmp)
        for name in ("1.node","2.node","1.raw"):
            private_file(root/name)
            shutil.copy(root/name,work/name)
        write_secret(work/"accounts.bin",batch)
        fixture(work,2,("admin "+password).encode(),1,19)
        with LAN(work,80,"update-") as lan:
            server = lan.add("server.img")
            lan.until("Core listening",[server])
            client = lan.add("check.img")
            lan.until("SERVICE exit=0",[client])
            require("Password update committed and session revoked" in client.log(),
                    "Core did not confirm rotation")
            lan.until("Core offline node=2",[server])
        after = database_rows(work/"1.raw")
        require(after.startswith(before), "MallDB history changed")
        changes = []
        for row in records(after[len(before):]):
            action,actor,node,target,result,op = struct.unpack_from("<6I",row,24)
            require(action not in (1,3,4,9), "Unexpected configuration or authentication change")
            if action==2:
                require((actor,node,result,op)==(1,2,0,10), "Unexpected account operation")
                changes.append(target)
        require(changes==[2,3,4,5,1], "Incomplete rotation")
        check_accounts(after,new)
        os.replace(work/"1.raw",stage/"1.raw")
        print(f"{root}: retained {len(before)//256} records, appended {len(after[len(before):])//256}",flush=True)


def prepare(root, stage, requested):
    current = read_handout(root/"accounts.txt")
    private_file(root/"accounts.bin")
    old = (root/"accounts.bin").read_bytes()
    require(len(old)==HEADER.size+6*ACCOUNT.size and HEADER.unpack_from(old)[::3]==(0x31434341,6),
            "Unexpected bootstrap schema")
    new = bytearray(old)
    for i,name in enumerate(NAMES):
        off = HEADER.size+i*ACCOUNT.size
        key,salt,digest,*_ = ACCOUNT.unpack_from(old,off)
        require(key==name.encode().ljust(32,b"\0") and
                hmac.compare_digest(verifier(current[name],salt),digest),
                "Current handout does not match bootstrap")
        if i < 5:
            salt = secrets.token_bytes(16)
            new[off+32:off+80] = salt+verifier(requested[name],salt)
    if all(current[name]==password for name,password in requested.items()):
        if (root/"1.raw").exists():
            check_accounts(database_rows(root/"1.raw"),old)
        print(f"{root}: already current")
        return False
    if os.path.lexists(root/"1.raw"):
        rotate(root,stage,old,new,current["admin"])
    write_secret(stage/"accounts.bin",new)
    write_secret(stage/"accounts.txt",handout(current|requested))
    for path in stage.iterdir():
        with path.open("rb") as f:
            os.fsync(f.fileno())
    sync(stage)
    return True


def sync(path):
    fd = os.open(path,os.O_DIRECTORY|os.O_RDONLY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def publish(root):
    # Complete a prepared publication even if a prior run stopped between
    # renames. The network launcher refuses a partially published profile.
    pending = root/PENDING
    private_directory(pending)
    for name in ("1.raw","accounts.bin","accounts.txt"):
        source = pending/name
        if os.path.lexists(source):
            private_file(source)
            os.replace(source,root/name)
            sync(root)
    pending.rmdir()
    sync(root)


def update(roots, credentials):
    if not __debug__:
        raise RuntimeError("Database inspection requires enabled integrity checks")
    requested = read_handout(credentials,NAMES[:5])
    with ExitStack() as stack:
        for root in roots:
            private_directory(root)
            fd = os.open(root,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
            stack.callback(os.close,fd)
            require(lock(fd),f"Stop the running network at {root} before updating accounts")
        ready = []
        for root in roots:
            if os.path.lexists(root/PENDING):
                publish(root)
            stage = Path(stack.enter_context(tempfile.TemporaryDirectory(dir=root)))
            if prepare(root,stage,requested):
                ready.append((root,stage))
        for root,stage in ready:
            os.rename(stage,root/PENDING)
            sync(root)
            publish(root)
            print(f"{root}: updated five development accounts",flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--credentials",type=Path,required=True)
    parser.add_argument("profiles",type=Path,nargs="+")
    args = parser.parse_args()
    update(args.profiles,args.credentials)
