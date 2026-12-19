from pathlib import Path
import tempfile
from lan import LAN

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp)) as lan:
    server = lan.add("socktest.img")
    lan.until("socket listener ready")
    client = lan.add("socktest.img")
    lan.until("PASS Ring 3 sockets and exit cleanup")
    assert all("TCP user data and EOF verified" in n.log() for n in lan.nodes)
    print("PASS protected Ring 3 streams, blocking, timeouts, EOF and exit cleanup")
