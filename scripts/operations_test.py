"""Direct Ring 3 MallProto clients including unauthorized requests."""
from pathlib import Path
import tempfile
import hashlib
import struct
from mallfs import HOME,DATA,checksum
from simulator import pixels
from auth import fixture
from database import inspect
from lan import LAN
from mall import layout
from provision import issue
from segment import prepare
from simulator import Simulator

with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    issue(root,5)
    rows=layout()
    rows[12]=(*rows[12][:10],2,*rows[12][11:])  # non-controllable fixture
    prepare(root,rows=rows)
    accounts=(root/"accounts.txt").read_bytes().splitlines()
    for i,role in enumerate([3,2,4,5,1]):
        fixture(root,2+i,accounts[role-1],role,21)
    with LAN(root,120,"operations-") as lan:
        server=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root) as sim:
            sim.change("fail",15)
            sim.change("timeout",17)
            sim.change("offline",19)
            lan.until("device=19 event=21 health=3")
            nodes=[lan.add("check.img") for _ in range(5)]
            lan.until("SERVICE exit=0",nodes)
            assert all("Scoped access verified" in n.log() for n in nodes[1:4])
            assert "Registry policy verified" in nodes[4].log()
            assert "Command safety" in nodes[0].log()
            assert [v[0] for v in sim.commands]==[11,15,17]
            assert server.log().count("Gateway atomic confirmation device=11 ")==1
            assert server.log().count("Gateway atomic confirmation ")==1
    records=inspect(root/"1.raw")
    actions=records[24::256]
    assert actions.count(24)==actions.count(25)==3 and actions.count(27)==2
    results=[i for i in range(0,len(records),256) if records[i+24]==25 and records[i+36]==11]
    assert len(results)==1
    pos=results[0]
    assert records[pos-256+24]==20 and records[pos-256+36]==11
    with LAN(root,80,"operations-replay-") as replay:
        replay.add("server.img")
        replay.until("Core listening")
    assert inspect(root/"1.raw").startswith(records)
    print("PASS atomic observation and confirmation, separate refusal and timeout, reboot replay")
    accessed=[records[i:i+256] for i in range(0,len(records),256) if records[i+24]==26]
    assert sum(r[44]==23 for r in accessed)==4
    grants=[r for r in accessed if r[44]==46]
    assert len(grants)==2 and len(accessed)==6
    assert {struct.unpack_from("<III",r,28) for r in grants}=={(1,6,10),(3,2,10)}
    with (root/"1.raw").open("rb") as f:
        f.seek(HOME*512)
        entries=[f.read(64) for _ in range(1024)]
        meta,=[m for m in entries if m.startswith(b"frame.ppm\0")]
        size,_,block=struct.unpack_from("<III",meta,44)
        f.seek(HOME*512+65536+8*(block-1))
        end,check=struct.unpack("<II",f.read(8))
        f.seek(DATA*512+4096*(block-1))
        raw=f.read(4096)
        assert end==0xffffffff and checksum(raw)==check
        ppm=raw[:size]
    assert hashlib.sha256(ppm).digest()==grants[-1][48:80]
    assert ppm.startswith(b"P6\n24 16\n255\n") and size==1165
    palette="0b1220 075264 146675 239b9c 55b2ae 9adfc8 224374 295397 3875ad 588ec2 89acd0 58427f 7966b1 a99ace c6b7dc e6edf7".split()
    values=[palette.index(ppm[i:i+3].hex()) for i in range(13,size,3)]
    assert bytes(16*a+b for a,b in zip(values[::2],values[1::2])) in [pixels(10,k) for k in range(24)]
    print("PASS two role-restricted export grants, latest PPM pixels, audit actor, camera, station and digest")
    assert actions.count(11)>=12 and actions.count(22)==1
    print("PASS scoped catalog, frames, incident ACK, denial, safety, timeout, duplicate, refusal, positive command and audit")
