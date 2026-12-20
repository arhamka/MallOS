"""Boot a disposable M5 deployment through the v2 catalog upgrade."""
from pathlib import Path
import tempfile

from accounttest import snapshot
from database import boot,inspect
from mall import encode,facilities,layout,PLACE
from provision import issue


def verify(root,source,n):
    media=root/"media"
    if source.exists():
        snapshot(source,media)
    else:
        media.mkdir(mode=0o700)
        issue(media,n)
    plan=media/"mall.bin"
    disk=media/"1.raw"
    plan.write_bytes(encode(layout()))
    boot(media,"Core listening")
    prefix=inspect(disk)
    assert prefix[24::256].count(18)==115
    rows=facilities()
    for idx,field,value in ((115,11,2),(116,3,9),(118,0,116)):
        bad=rows.copy()
        changed=list(rows[idx])
        changed[field]=value
        bad[idx]=tuple(changed)
        plan.write_bytes(encode(bad))
        boot(media,"MallDB rejected")
        assert inspect(disk)==prefix
    plan.write_bytes(encode(rows))
    fault=media/"1.fault"
    fault.write_text('[inject-error]\nevent = "write_aio"\niotype = "write"\nsector = "0"\nerrno = "5"\n')
    assert "VirtIO block status=" in boot(media,"MallDB rejected")
    fault.unlink()
    log=boot(media,"Core listening")
    assert "PASS MallFS v2 replay" in log and "plan v2 places=139" in log
    data=inspect(disk)
    assert data.startswith(prefix)
    assert data[24::256].count(28)==24 and data[24::256].count(29)==1
    for index,row in enumerate(rows[115:]):
        off=len(prefix)+index*256
        assert data[off+48:off+96]==PLACE.pack(*row)
    boot(media,"Core listening")
    again=inspect(disk)
    assert again[:-256]==data
    plan.write_bytes(encode(layout()))
    boot(media,"MallDB rejected")
    assert inspect(disk)==again
    print(f"PASS {n+1} guests' schema, {len(prefix)//256} prefix records, invalid bindings, WAL, 24 unique anchors, reboot and downgrade refusal")


if __name__=="__main__":
    for name,n in (("private",3),("private-five",5)):
        with tempfile.TemporaryDirectory() as tmp:
            verify(Path(tmp),Path(name),n)
