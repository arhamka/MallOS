from pathlib import Path
import tempfile
from lan import LAN
from provision import issue


def exercise(scenario):
    with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp), 55, scenario+"-") as lan:
        issue(lan.root, 1, scenario)
        host = lan.add("tlstest.img")
        lan.until("TLS listening")
        client = lan.add("tlstest.img")
        records = []

        def inspect(node, data):
            if data[12:14] != b"\x08\0" or data[23] != 6:
                return True
            start = 34 + (data[46] >> 4)*4
            body = data[start:]
            assert b"MallOS confidential payload" not in data
            if body.startswith(b"\x17\x03\x03"):
                records.append(node.id)
                if scenario == "tamper" and node == client:
                    # Alter a ciphertext byte and repair only the TCP checksum.
                    pkt = bytearray(data)
                    pkt[start+14] ^= 1
                    pkt[50:52] = bytes(2)
                    length = int.from_bytes(pkt[16:18], "big") - 20
                    tcp = pkt[26:34] + b"\0\x06" + length.to_bytes(2, "big") + pkt[34:34+length]
                    if length & 1:
                        tcp += b"\0"
                    total = sum(int.from_bytes(tcp[i:i+2], "big") for i in range(0,len(tcp),2))
                    while total >> 16:
                        total = (total >> 16) + (total & 65535)
                    pkt[50:52] = (65535-total).to_bytes(2, "big")
                    host.send.extend(len(pkt).to_bytes(4,"big")+pkt)
                    return False
            return True

        lan.filter = inspect
        if scenario == "valid":
            lan.until("TLS authenticated echo")
            lan.until("CRYPTO probe exit=0")
            assert all("MallProto verified" in n.log() for n in lan.nodes)
            assert 1 in records and 2 in records
        else:
            target = client if scenario in ("name", "pin") else host
            lan.until("TLS rejected", [target])
            assert all("TLS authenticated echo" not in n.log() for n in lan.nodes)
            error = [line for line in target.log().splitlines() if "TLS rejected" in line][-1]
            print(error)
            assert ("engine=7 " in error if scenario == "tamper" else f"validator={dict(expired=54, name=56).get(scenario, 62)}" in error)
        print("PASS TLS", scenario, flush=True)


if __name__ == "__main__":
    import sys
    from concurrent.futures import ThreadPoolExecutor
    cases = sys.argv[1:] or ("valid", "unknown", "trust", "expired", "name", "pin", "tamper")
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(exercise, cases))
