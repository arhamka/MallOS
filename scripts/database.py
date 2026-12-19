"""Check replay and corruption detection independently of MallFS checksums."""
import hashlib
from pathlib import Path
import struct
import tempfile
from lan import LAN
from mallfs import checksum, HOME, DATA, TABLE_BYTES
from provision import issue


def boot(root, marker):
    with LAN(root, 40, "db-") as lan:
        n = lan.add("server.img")
        lan.until(marker)
        return n.log()


def inspect(disk):
    with disk.open("rb") as f:
        f.seek(HOME*512)
        meta = f.read(64)
        assert meta[:5] == b"core\0"
        size, = struct.unpack_from("<I", meta, 44)
        assert 0 < size <= 128*1024*1024 and not size % 256
        block, = struct.unpack_from("<I",meta,52)
        rows = bytearray()
        while len(rows) < size:
            assert 1 <= block <= 32768
            f.seek(HOME*512+65536+8*(block-1))
            link, check = struct.unpack("<II",f.read(8))
            f.seek(DATA*512+4096*(block-1))
            data = f.read(4096)
            assert checksum(data) == check
            rows.extend(data[:size-len(rows)])
            block = link
        assert block == 0xffffffff
    tip = bytes(32)
    for off in range(0,size,256):
        r = rows[off:off+256]
        assert r[:4] == b"MLDB" and int.from_bytes(r[8:16],"little") == off//256+1
        assert r[192:224] == tip
        tip = hashlib.sha256(r[:224]).digest()
        assert tip == r[224:]
    return rows


def test(root):
    issue(root)
    disk = root/"1.raw"
    boot(root, "Core listening")
    before = inspect(disk)
    assert len(before) == 11*256
    for row in (root/"accounts.txt").read_bytes().splitlines():
        assert row.split()[1] not in before
    (root/"accounts.bin").unlink()
    assert "MallDB replay records=11" in boot(root,"Core listening")
    rows = inspect(disk)
    assert rows[:-256] == before
    fault = root/"1.fault"
    fault.write_text('[inject-error]\nevent = "write_aio"\niotype = "write"\nsector = "0"\nerrno = "5"\n')
    assert "VirtIO block status=" in boot(root, "MallDB rejected")
    with disk.open("rb") as f:
        f.seek(512)
        assert f.read(4) == b"LOG2"
    fault.unlink()
    log = boot(root,"Core listening")
    assert "PASS MallFS v2 replay" in log and "MallDB replay records=13" in log
    assert len(inspect(disk)) == 14*256
    # Alter an account byte and recompute only the filesystem integrity
    # fields so that the guest's independent database validation runs.
    with disk.open("r+b") as f:
        head = bytearray(f.read(512))
        f.seek(HOME*512)
        meta = bytearray(f.read(TABLE_BYTES))
        f.seek(DATA*512)
        block = bytearray(f.read(4096))
        block[256+48] ^= 1
        struct.pack_into("<I",meta,65536+4,checksum(block))
        struct.pack_into("<I",head,20,checksum(meta))
        struct.pack_into("<I",head,508,checksum(head[:508]))
        for sector,data in [(0,head),(HOME,meta),(DATA,block)]:
            f.seek(sector*512)
            f.write(data)
    log = boot(root,"MallDB rejected")
    assert "MOUNT MallFS v2" in log and "Core listening" not in log
    print("PASS database bootstrap, reboot, interrupted home write, chain and corruption refusal")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        test(Path(tmp))
