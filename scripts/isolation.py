"""Exercise the two actual NICs and wrong-interface TCP connections."""
from pathlib import Path
import socket
import tempfile
from auth import fixture
from lan import LAN
from provision import issue
from segment import prepare

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),75,"isolation-") as lan:
    root=lan.root
    issue(root)
    good,bad=prepare(root,True)
    fixture(root,2,(root/"accounts.txt").read_bytes().splitlines()[0],1,20)
    server=lan.add("server.img")
    lan.until("Core listening")
    assert "IPv4 10.78.0.1/24" in server.log()
    with socket.create_connection(("127.0.0.1",good),3) as s:
        assert len(s.recv(32,socket.MSG_WAITALL))==32
    lan.until("Gateway challenge sent")
    with socket.create_connection(("127.0.0.1",bad),3) as s:
        try:
            assert not s.recv(1)
        except ConnectionResetError:
            pass
    node=lan.add("check.img")
    lan.until("SERVICE exit=0",[node])
    assert "Station device path denied" in node.log() and "Core heartbeat verified" in node.log()
    assert "IPv4 10.78" not in node.log()
    print("PASS dual NIC, field challenge, mTLS heartbeat and both wrong-interface refusals")
