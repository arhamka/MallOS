"""Direct Ring 3 MallProto clients including unauthorized requests."""
from pathlib import Path
import tempfile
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
    records=inspect(root/"1.raw")
    actions=records[24::256]
    assert actions.count(24)==actions.count(25)==3 and actions.count(26)==4 and actions.count(27)==2
    assert actions.count(11)>=12 and actions.count(22)==1
    print("PASS scoped catalog, frames, incident ACK, denial, safety, timeout, duplicate, refusal, positive command and audit")
