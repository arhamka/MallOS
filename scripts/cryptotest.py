from pathlib import Path
import tempfile
from lan import LAN

with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp)) as lan:
    node = lan.add("cryptotest.img")
    lan.until("CRYPTO probe exit=0")
    assert "SHA256 and Argon2id known answers verified" in node.log()
    assert "DRBG, wipe and UTC verified" in node.log()
    print("PASS guest crypto vectors, DRBG, wipe and UTC")
