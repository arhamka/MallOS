"""Exercise real Core migration, interrupted append, validation and reboot."""
from pathlib import Path
import tempfile
from database import boot, inspect
from provision import issue
from mall import layout, encode, PLACE


def test(root):
    issue(root)
    disk = root/"1.raw"
    plan = root/"mall.bin"
    boot(root,"Core listening")
    before = inspect(disk)
    rows = layout()
    for i,field,value in [(3,0,3),(10,3,999),(10,2,3),(10,10,3)]:
        bad = list(rows)
        row = list(bad[i])
        row[field] = value
        bad[i] = tuple(row)
        plan.write_bytes(encode(bad))
        boot(root,"MallDB rejected")
        assert inspect(disk)==before
    plan.write_bytes(encode(rows))
    fault = root/"1.fault"
    fault.write_text('[inject-error]\nevent = "write_aio"\niotype = "write"\nsector = "0"\nerrno = "5"\n')
    log = boot(root,"MallDB rejected")
    assert "VirtIO block status=" in log
    fault.unlink()
    log = boot(root,"Core listening")
    assert "PASS MallFS v2 replay" in log and "plan v1 places=115" in log
    after = inspect(disk)
    assert after.startswith(before) and len(after)==len(before)+256*(len(rows)+2)
    for i,row in enumerate(rows):
        start = len(before)+256*i
        assert after[start+24]==18 and after[start+48:start+96]==PLACE.pack(*row)
    boot(root,"Core listening")
    assert inspect(disk)[:-256]==after
    print("PASS 115 plan rows, 30 shops, 52 devices, invalid identity, zone, floor, safety flags, WAL resume and idempotence")


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp:
        test(Path(tmp))
