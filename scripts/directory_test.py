"""Five roles, mixed public and restricted fields, version checks and replay."""
from pathlib import Path
import tempfile
from auth import fixture
from database import inspect
from gui import LAN
from mall import facilities
from provision import issue
from segment import prepare

with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    issue(root,5)
    prepare(root,rows=facilities())
    accounts=(root/"accounts.txt").read_bytes().splitlines()
    for role in range(1,6):
        fixture(root,role+1,accounts[role-1],role,25)
    with LAN(root,90,"directory-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        clients=[lan.add("check.img") for _ in range(5)]
        lan.until("SERVICE exit=0",clients)
        assert all("Verified scoped directory" in n.log() for n in clients)
    prefix=inspect(root/"1.raw")
    assert prefix[24::256].count(32)==32
    (root/"2.test").unlink()
    fixture(root,2,accounts[0],1,26)
    with LAN(root,60,"directory-reboot-") as lan:
        lan.add("server.img")
        lan.until("Core listening")
        admin=lan.add("check.img")
        lan.until("SERVICE exit=0",[admin])
        assert "Verified listing replay" in admin.log()
    data=inspect(root/"1.raw")
    assert data.startswith(prefix) and data[24::256].count(32)==32
    print("PASS directory 30 contacts, five scopes, status, hours, own update, stale and invalid edits, reboot")
