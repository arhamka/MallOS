from pathlib import Path
import tempfile
from auth import fixture
from lan import LAN
from provision import issue

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),90,"presence-") as lan:
    root = lan.root
    issue(root)
    accounts = (root/"accounts.txt").read_bytes().splitlines()
    fixture(root,2,accounts[1],2,10)
    fixture(root,3,accounts[2],3,11)
    server = lan.add("server.img")
    lan.until("Core listening")
    a,b = [lan.add("check.img") for _ in range(2)]
    lan.until("presence interruption ready",[a])
    a.monitor("set_link nic off")
    lan.until("NET link down",[a])
    lan.until("Core stale node=2",[server])
    lan.until("Core offline node=2",[server])
    a.monitor("set_link nic on")
    lan.until("NET link up",[a])
    lan.until("SERVICE exit=0",[a,b])
    assert "presence reauthenticated" in a.log()
    assert "uninterrupted peer verified" in b.log()
    assert "Core stale node=3" not in server.log() and server.log().count("Core online node=2")==2
    print("PASS stale, offline, re-authenticated recovery and unaffected peer")
