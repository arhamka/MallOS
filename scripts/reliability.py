"""Six isolated guests and a real monotonic-hour acceptance run."""
import argparse
import collections
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile
import time

from database import inspect
from desktop import desktop
from gui import LAN, keys, pause, shot
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from mixed_test import footprint
from provision import issue
from qemu import GTK
from resource_test import sample
from segment import prepare
from simulator import Simulator


def utc():
    return datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="milliseconds")


def recent(n):
    if n.vm.poll() is not None:
        n.log()
    with n.serial.open("rb") as f:
        f.seek(max(0,n.serial.stat().st_size-24576))
        return f.read().decode(errors="replace").rsplit("\n",1)[0]


def await_new(lan,node,offset,pattern,limit=14):
    until=time.monotonic()+limit
    while time.monotonic()<until:
        lan.pump()
        with node.serial.open("rb") as f:
            f.seek(offset)
            match=re.search(pattern,f.read().decode(errors="replace"))
        if match:
            return match
    node.log()
    raise TimeoutError((node.id,pattern))


def pos(n):
    return n.serial.stat().st_size


def snapshot(lan,sim):
    logs=[recent(n) for n in lan.nodes]
    services=[sample(log,"SERVICES devices=") for log in logs]
    metrics=sample(logs[0],"Metrics proc=")
    stats=sample(logs[0],"Core stats secure=")
    field=sample(logs[0],"Field reports=")
    disk=sample(logs[0],"Capacity blocks=")
    assert sim.is_alive() and not sim.error
    assert stats["online"]==stats["sessions"]==5 and stats["failures"]==stats["stale"]==0,stats
    assert metrics["online"]==76 and not disk["journal_errors"] and not field["rejected"]
    for row in services:
        assert row["apps"]==1 and row["dropped"]==0 and row["heap"]>0
        assert not any(row[k] for k in ("channels","messages","mappings"))
    return dict(rss_mib=footprint(lan)[2],services=services,core=stats,field=field,
                metrics=metrics,capacity=disk,issued=len(sim.commands))


def review(lan,ui,x,y,target):
    core=lan.nodes[0]
    start=pos(core)
    ui.click(x,y)
    ui.click(770,400)
    await_new(lan,core,start,rf"Gateway device={target} event=25 .*?outcome=2 ")


def operations(lan,sim,first):
    core,admin,manager,security,operator,tenant=lan.nodes
    # Ordinary staff door 11. State changes only on a simulator reply.
    ui=Screen(lan,security)
    ui.nav(3)
    review(lan,ui,1100,628,11)
    ui.nav(2)
    ui=Screen(lan,operator)
    ui.nav(7)
    ui.click(912,365)
    review(lan,ui,1100,327,117)
    if first:
        lan.until("manual=1 enabled=0",[operator])
        ui.click(1100,458)
        ui.click(888,426)
        ui.click(945,606)
        ui.click(770,400)
        lan.until("manual=0 enabled=1",[operator,admin])
    ui=Screen(lan,manager)
    ui.nav(8)
    review(lan,ui,800,428,118)
    ui.nav(6)
    ui=Screen(lan,tenant)
    ui.nav(9)
    ui.click(1153,412)
    if first:
        ui.click(593,363)
    ui.click(393,457)
    keys(lan,tenant,*("18" if first else "1"))
    before=pos(tenant)
    ui.click(977,605)
    ui.click(763,400)
    await_new(lan,tenant,before,"source=1 action="+("36" if first else "35"))
    ui.nav(10)
    ui.click(347,167)
    ui=Screen(lan,admin)
    ui.nav(2)
    pause(lan,1.3)
    before=pos(core)
    ui.click(1165,629)
    ui.click(764,400)
    await_new(lan,core,before,"Core exported camera=10 audit=")
    ui.nav(10)
    ui.click(351,163)
    if first:
        sim.change("peak",116)
        lan.until("source=116 action=21",[admin,manager,operator])
        sim.change("normal",116)
        lan.until("level=0 error=0",[core])
        assert [v for i,_,v in sim.commands if i==117]==[42,42,0]
        assert "source=116 action=21" not in tenant.log()+security.log()
    assert not any("source=1 action=36" in n.log() for n in lan.nodes[1:-1])


def camera_fault(lan,sim):
    core=lan.nodes[0]
    offset=pos(core)
    sim.change("loss",10)
    event=await_new(lan,core,offset,r"Gateway device=10 event=(?:20|21) health=1 bits=1 .*?seq=(\d+)\r?\n")
    start=time.monotonic()
    expected=f"state device=10 version={event[1]} health=1 bits=1"
    while not all(expected in recent(n) for n in lan.nodes[1:4]):
        lan.pump()
        if time.monotonic()-start>10:
            raise TimeoutError(expected)
    latency=time.monotonic()-start
    assert all(expected not in recent(n) for n in lan.nodes[4:])
    offset=pos(core)
    sim.change("normal",10)
    await_new(lan,core,offset,"Gateway device=10 event=20 health=1 bits=0 ")
    return latency


def orbit(lan):
    node=lan.nodes[1]
    ui=Screen(lan,node)
    ui.nav(0)
    ui.nav(1)
    ui.click(510,107)
    ui.click(517,637)
    pause(lan,.45)
    before=pos(node)
    start=time.monotonic()
    ui.click(673,106)
    m=await_new(lan,node,before,r"Orbit end frames=(\d+) elapsed=(\d+) render=(\d+) max=(\d+) ",35)
    elapsed=time.monotonic()-start
    assert int(m[2])>=4000 and int(m[1])>10
    ui.click(465,165)
    pause(lan,.35)
    ui.click(368,436)
    await_new(lan,node,before,"Twin pick=41 kind=5")
    ui.click(512,108)
    ui.nav(0)
    return dict(frames=int(m[1]),seconds=elapsed,fps=int(m[1])/elapsed)


def restart(lan,account):
    core=lan.nodes[0]
    n=lan.nodes[-1]
    assert n.id==6
    identity=hashlib.sha256((lan.root/"6.node").read_bytes()).digest()
    before=pos(core)
    original=n.log()
    lan.selector.unregister(n.sock)
    lan.nodes.remove(n)
    n.stop()
    await_new(lan,core,before,"Core offline node=6",30)
    # Require fresh recovery evidence, never the pre-disconnect summary.
    offline=pos(core)
    for peer in lan.nodes:
        peer.log()
    lan.prefix+="restart-"
    n=lan.add("workstation.img",6)
    lan.until("MallShell secure",[n])
    login(lan,n,account)
    await_new(lan,core,offline,"online=5 sessions=5 stale=0")
    assert hashlib.sha256((lan.root/"6.node").read_bytes()).digest()==identity
    shot(lan,n,"soak-recovered")
    return original


def validate_core(before,window,after):
    # A killed station stops heartbeats. Require exactly the prescribed
    # timeout sequence, including the transient single stale peer.
    transitions=r"Core (stale|offline|online|recovered) node=(\d+)"
    assert not re.search(transitions,before+after)
    assert re.findall(transitions,window)==[("stale","6"),("offline","6"),("online","6")]
    left,rest=window.split("Core stale node=6")
    stale,right=rest.split("Core offline node=6")
    assert "online=4 sessions=5 stale=1 " in stale
    assert not re.search(r"stale=[1-9]",before+left+right+after)
    assert not re.search(r"stale=(?![01] )\d+",stale)
    log=before+window+after
    assert not re.search(r"Gateway device=\d+ event=\d+ health=[23] |journal_errors=[1-9]|failures=[1-9]",log)
    assert not re.search(r"Gateway challenge sent|MallDB rejected|command rejected",log)
    return stale.count("stale=1 ")


def exercise(root,seconds,accel,write):
    issue(root,5,idle=3600,lifetime=14400)
    prepare(root,rows=facilities())
    rows=(root/"accounts.txt").read_text().splitlines()
    rehearsal=seconds<3600
    prefix="rehearsal-" if rehearsal else "soak-"
    with desktop(root),LAN(root,seconds+440,prefix) as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.5) as sim:
            lan.until("device=139 event=20 health=1")
            assert len(sim.devices)==76
            lan.display=GTK
            nodes=[lan.add("workstation.img") for _ in range(5)]
            lan.until("MallShell secure",nodes)
            for i,node in enumerate(nodes):
                login(lan,node,rows[i])
            lan.until("online=5 sessions=5 stale=0",[core])
            ui=Screen(lan,nodes[2])
            ui.nav(2)
            pause(lan,2)
            shot(lan,nodes[2],"soak-camera")
            start=time.monotonic()
            stamp=utc()
            first=snapshot(lan,sim)
            write("start",start_utc=stamp,accelerator=accel,devices=len(sim.devices),
                  nodes=["Core-1","Admin-2","Manager-3","Security-4","Facilities-5","Tenant-6"],**first)
            marker=pos(core)
            operations(lan,sim,True)
            write("initial",seconds=time.monotonic()-start,issued=len(sim.commands))
            old=None
            turns=0
            last=first
            next_commands=90 if rehearsal else 480
            while True:
                current=time.monotonic()-start
                if old is None and turns>=1:
                    down=pos(core)
                    old=restart(lan,rows[4])
                    up=pos(core)
                    write("restart",seconds=time.monotonic()-start,station=6)
                if current>=next_commands:
                    operations(lan,sim,False)
                    next_commands+=480
                latency=camera_fault(lan,sim)
                animation=orbit(lan)
                pause(lan,1.5)
                snap=snapshot(lan,sim)
                assert snap["field"]["reports"]>last["field"]["reports"]
                assert snap["field"]["frames"]>last["field"]["frames"]
                last=snap
                turns+=1
                write("sample",seconds=time.monotonic()-start,latency=latency,orbit=animation,**snap)
                if time.monotonic()-start>=seconds and old and (not rehearsal or next_commands>90):
                    break
                pause(lan,max(0,min(60,seconds-current)-(time.monotonic()-start-current)))
            duration=time.monotonic()-start
            stop=utc()
            assert duration>=seconds
            write("end",end_utc=stop,seconds=duration,turns=turns)
            assert old and len(lan.nodes)==6
            for log in [old]+[n.log() for n in lan.nodes]:
                assert not re.search(r"PANIC|MallShell exited|SERVICE exit=|dropped=[1-9]|Login rejected|MallShell offline|Session ended",log)
            raw=core.serial.read_bytes()
            after=raw[marker:].decode(errors="replace")
            stale=validate_core(*(raw[i:j].decode(errors="replace") for i,j in
                                  ((marker,down),(down,up),(up,len(raw)))))
            write("presence",expected_stale_samples=stale,unexpected_outages=0)
            faults={int(i) for i in re.findall(r"Gateway device=(\d+) event=21 ",after)}
            assert faults=={10,116},faults
            assert not any("state device=" in s for s in (old,lan.nodes[5].log()))
            assert not any("state device=10 " in n.log() for n in lan.nodes[4:])
            assert not any("command rejected" in n.log() for n in lan.nodes[1:])
            assert sim.commands and {i for i,_,_ in sim.commands}=={11,117,118}
            commands=len(sim.commands)
            shot(lan,core,"soak-core")
    records=inspect(root/"1.raw")
    actions=collections.Counter(records[24::256])
    assert actions[24]==actions[25]==commands and actions[8]==6 and actions[9]==0
    assert actions[21]>=2 and actions[30] and actions[36] and actions[35]
    with LAN(root,180,prefix+"replay-") as replay:
        recovered=replay.add("server.img")
        replay.until("Core listening",[recovered])
        assert f"MallDB replay records={len(records)//256}" in recovered.log()
        assert "Energy replay buckets=" in recovered.log()
    assert inspect(root/"1.raw").startswith(records)
    write("audit",actions=dict(actions),records=len(records)//256,
          replay=True,prefix_preserved=True,commands=commands,incidents=actions[21])


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rehearsal",action="store_true")
    args=parser.parse_args()
    accel=os.environ["ACCEL"]
    if not __debug__ or accel not in ("kvm","tcg"):
        raise RuntimeError("Use normal Python with ACCEL set to kvm or tcg")
    seconds=145 if args.rehearsal else 3600
    mode="rehearsal" if args.rehearsal else "soak"
    dest=Path("build/evidence")/accel/(mode+"-"+str(time.time_ns())+".jsonl")
    print(dest,flush=True)
    with tempfile.TemporaryDirectory() as tmp,dest.open("x") as evidence:
        def write(event,**data):
            row=dict(event=event,utc=utc(),**data)
            evidence.write(json.dumps(row,separators=(",",":"))+"\n")
            evidence.flush()
            print(event,row["utc"],round(data.get("seconds",0),2),data.get("field",""),flush=True)
        exercise(Path(tmp),seconds,accel,write)
    print(f"PASS {mode} {accel} >= {seconds}s and independent audit replay",flush=True)
