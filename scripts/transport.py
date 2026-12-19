"""Verify the wire exchange and discard one real TCP data segment."""
from pathlib import Path
import tempfile
from lan import LAN


def test():
    with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp)) as lan:
        a, b = [lan.add("iptest.img") for _ in range(2)]
        seen = set()
        dropped = []

        def inspect(node, pkt):
            if pkt[12:14] == b"\x08\x06":
                seen.add(("arp", pkt[21]))
            if pkt[12:14] == b"\x08\x00":
                seen.add((node.id, pkt[23]))
                if pkt[23] == 6 and node == b and b"MallOS transport probe" in pkt:
                    dropped.append(pkt[38:42])
                    return len(dropped) != 1
            return True

        lan.filter = inspect
        lan.until("PASS TCP payload and FIN")
        assert "PASS ICMP and UDP" in b.log()
        assert {("arp", 1), ("arp", 2)} <= seen
        assert all((i, p) in seen for i in (1, 2) for p in (1, 6, 17))
        assert len(dropped) >= 2 and dropped[0] == dropped[1]
        print("PASS ARP, ICMP, UDP, TCP retransmit and FIN")


if __name__ == "__main__":
    test()
