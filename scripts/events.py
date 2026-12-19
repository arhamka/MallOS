from pathlib import Path
import tempfile
from auth import fixture
from lan import LAN
from provision import issue

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),90,"events-") as lan:
    root = lan.root
    issue(root)
    accounts = (root/"accounts.txt").read_bytes().splitlines()
    fixture(root,2,accounts[0],1,12)
    fixture(root,3,accounts[1],2,13)
    server = lan.add("server.img")
    lan.until("Core listening")
    a = lan.add("check.img")
    lan.until("waiting for remote event",[a])
    b = lan.add("check.img")
    lan.until("SERVICE exit=0",[a,b])
    assert "authorized replay verified" in a.log()
    assert all("subscription verified" in n.log() for n in (a,b))
    fixture(root,4,accounts[4],5,14)
    c = lan.add("check.img")
    lan.until("SERVICE exit=0",[c])
    assert "history fallback verified" in c.log()
    print("PASS shared event delivery, private scope, duplicate read, disconnect and replay")
