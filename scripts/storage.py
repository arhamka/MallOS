"""Exercise v2 on disposable guest media, including migration from an actual v1 boot."""
from pathlib import Path
import shutil
import tempfile
import mallfs
from qemu import OVMF, command, data_drive, format_data, smoke_test


def test(root):
    vars_file = root / "vars.fd"
    shutil.copyfile(OVMF / "OVMF_VARS_4M.fd", vars_file)
    probe = root / "probe.img"
    server = root / "server.img"
    for image in (probe, server):
        shutil.copyfile(Path("build") / image.name, image)

    def boot(disk, image=probe, cut=False):
        smoke_test(command(image, vars_file)+data_drive(disk), image, cut)
        return image.with_suffix(".log").read_text()

    old, new, small = [root / name for name in ("old", "new", "small")]
    format_data(old)
    boot(old)
    before = old.read_bytes()
    mallfs.create(new, old)
    assert old.read_bytes() == before
    assert "MallFS migration verified" in boot(new)
    mallfs.create(small, blocks=16, inodes=16)
    assert "MallFS exhaustion verified" in boot(small)
    with small.open("r+b") as disk:
        disk.seek(-1536, 2)
        disk.write(b"\1")
    boot(small, cut=True)
    with small.open("r+b") as disk:
        disk.seek(-1536, 2)
        disk.write(b"\0")
    raw = small.read_bytes()
    boundary = mallfs.DATA*512 + 4095
    log = 643*512 + 4095
    assert raw[512:516] == b"LOG2" and raw[log:log+2] == b"TX"
    assert raw[boundary:boundary+2] == bytes((i*71+i//29) % 256 for i in (4095, 4096))
    damaged = root / "damaged"
    for offset in (log+1, 512+508, mallfs.HOME*512+1024):
        bad = bytearray(raw)
        bad[offset] ^= 1
        damaged.write_bytes(bad)
        assert "WARN MallFS rejected" in boot(damaged, server) and damaged.read_bytes() == bad
    result = boot(small)
    assert "PASS MallFS v2 replay" in result and "persistent value two" in result
    assert small.read_bytes()[boundary:boundary+2] == b"TX"
    shutil.copyfile(probe.with_suffix(".log"), "build/storage.log")
    print("PASS v2 migration, exhaustion, unaligned writes, power cut, corruption and replay")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        test(Path(tmp))
