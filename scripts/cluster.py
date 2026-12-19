"""Four disposable, independently booted MallOS machines on the workstation LAN."""
from pathlib import Path
import tempfile

from lan import LAN
from mallfs import DATA


def cluster(root):
    with LAN(root, timeout=60) as lan:
        server = lan.add("lantest.img")
        lan.until("socket listener ready")
        stations = [lan.add("lantest-client.img") for _ in range(3)]
        lan.until("three simultaneous streams", [server])
        lan.until("PASS Ring 3 sockets and exit cleanup")
        for node in lan.nodes:
            assert f"NET IPv4 10.77.0.{node.id}/24" in node.log()
            assert "TCP user data and EOF verified" in node.log()
        assert all("INFO MallOS role=workstation" in n.log() for n in stations)
        assert "INFO MallOS role=server" in server.log()
    for node in lan.nodes:
        assert node.vm.poll() is not None
        with (root / f"{node.id}.raw").open("rb") as data:
            data.seek(DATA*512)
            assert int.from_bytes(data.read(8), "little") == node.id
    print("PASS four VMs, three simultaneous TCP streams, independent MallFS records and cleanup")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        cluster(Path(tmp))
