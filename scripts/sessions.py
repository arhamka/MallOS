from pathlib import Path
import tempfile
from auth import fixture
from lan import LAN
from provision import issue

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),90,"sessions-") as lan:
    root = lan.root
    issue(root,idle=3,lifetime=10)
    accounts = (root/"accounts.txt").read_bytes().splitlines()
    fixture(root,2,accounts[1],2,8)
    fixture(root,3,accounts[2],3,9)
    fixture(root,4,accounts[4],5,18)
    server = lan.add("server.img")
    lan.until("Core listening")
    clients = [lan.add("check.img") for _ in range(3)]
    lan.until("SERVICE exit=0",clients)
    assert "idle expiration verified" in clients[0].log()
    assert "session reconnect verified" in clients[1].log()
    assert "absolute expiration verified" in clients[2].log()
    assert server.log().count("Core online node=3") == 6
    print("PASS idle and absolute expiry, five fresh TLS reconnects and old token refusal")
