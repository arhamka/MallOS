"""Simultaneous native commands, live frames and private inventory. Disposable media only."""
from pathlib import Path
import os
import re
import tempfile
import time

from database import inspect
from desktop import desktop
from gui import LAN,keys,pause,shot,region
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def footprint(lan):
    cpu=resident=0
    for n in lan.nodes:
        stat=Path(f"/proc/{n.vm.pid}/stat").read_text().split()
        cpu+=int(stat[13])+int(stat[14])
        resident+=int(stat[23])
    return time.monotonic(),cpu/os.sysconf("SC_CLK_TCK"),resident*os.sysconf("SC_PAGESIZE")//1048576


def cycle(root):
    issue(root,5,idle=600)
    prepare(root,rows=facilities())
    rows=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,240,"mixed-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            nodes=[lan.add("workstation.img") for _ in range(5)]
            lan.until("MallShell secure",nodes)
            for i,node in enumerate(nodes):
                login(lan,node,rows[i])
            admin,manager,security,facilities_node,tenant=nodes
            lan.until("online=5 sessions=5 stale=0",[core])
            start,cpu,mem=footprint(lan)
            marker=len(core.log())
            video=Screen(lan,security)
            video.nav(2)
            pause(lan,1)
            before=video.capture("mixed-video")
            assert bytes.fromhex("e6edf7") in region(before,848,349,312,208)
            power=Screen(lan,manager)
            power.nav(6)
            lights=Screen(lan,facilities_node)
            lights.nav(7)
            lights.click(912,365)
            lights.click(1090,330)
            lights.click(780,400)
            lan.until("health=1 bits=42 incident=",[facilities_node,manager,admin])
            lan.until("manual=1 enabled=0",[facilities_node])
            lights.click(1100,458)
            lights.click(887,427)
            lights.click(945,606)
            lights.click(780,400)
            lan.until("manual=0 enabled=1",[manager,facilities_node,admin])
            pa=Screen(lan,admin)
            pa.nav(8)
            pa.click(794,429)
            pa.click(780,400)
            lan.until("bits=9 incident=",[manager,security,admin,facilities_node])
            assert "device=118 " not in tenant.log()
            stock=Screen(lan,tenant)
            stock.nav(9)
            stock.click(1153,412)
            stock.click(593,363)
            stock.click(393,457)
            keys(lan,tenant,"1","8")
            stock.click(977,605)
            stock.click(763,400)
            lan.until("source=1 action=36",[tenant])
            pause(lan,1.3)
            assert bytes.fromhex("fbbf24") in region(stock.capture("mixed-low"),1090,335,130,42)
            assert not any("source=1 action=36" in n.log() for n in nodes[:-1])
            sim.change("peak",116)
            lan.until("device=116 event=21",[core])
            lan.until("source=116 action=21",[manager,facilities_node,admin])
            assert "source=116 action=21" not in security.log()+tenant.log()
            sim.change("normal",116)
            lan.until("level=0 error=0",[core])
            assert [v for i,_,v in sim.commands if i==117]==[42,42,0]
            assert [v for i,_,v in sim.commands if i==118]==[1]
            assert "health=2 " not in core.log()[marker:]
            last=shot(lan,security,"m6-mixed-video-later")
            assert bytes.fromhex("e6edf7") in region(last,848,349,312,208)
            shot(lan,core,"m6-core")
            started=time.monotonic()
            for i in (116,117,118):
                sim.change("offline",i)
            def wait_health(ids,health,offset):
                for i in ids:
                    pattern=rf"device={i} event=\d+ health={health} "
                    while not re.search(pattern,core.log()[offset:]):
                        lan.pump()
                return time.monotonic()-started
            stale=wait_health((116,117,118),2,marker)
            offline=wait_health((116,117,118),3,marker)
            step=len(core.log())
            for i in (116,117,118):
                sim.change("online",i)
            restored=wait_health((116,117,118),1,step)
            pause(lan,2)
            end,cpu_end,mem_end=footprint(lan)
            assert all("MallShell offline" not in n.log() and not re.search(r"dropped=[1-9]",n.log()) for n in nodes)
            stats=re.findall(r"Metrics proc=(\d+) threads=(\d+) ready=(\d+) queued=(\d+) lag=(\d+) commit_ms=(\d+) poll_ms=(\d+) online=(\d+) pending=(\d+)",core.log()[marker:])
            assert stats and stats[-1][-2:]==("76","0")
            maxima=[max(map(int,v)) for v in zip(*stats)]
            reports=re.findall(r"Field reports=(\d+) rejected=(\d+) frames=(\d+)",core.log()[marker:])
            assert int(reports[-1][0])>int(reports[0][0]) and int(reports[-1][2])>int(reports[0][2])
            print(f"PASS mixed six-guest run {end-start:.2f}s, QEMU CPU {(cpu_end-cpu)/(end-start):.2f} cores, RSS {mem} to {mem_end} MiB, transitions {stale:.2f}/{offline:.2f}/{restored:.2f}s, maxima {maxima}, field {reports[0]} to {reports[-1]}",flush=True)
    data=inspect(root/"1.raw")
    assert {21,24,25,30,33,36}<=set(data[24::256])
    with LAN(root,115,"mixed-restore-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        assert "Energy replay buckets=" in core.log()
        with Simulator(root,.25):
            lan.until("device=139 event=20 health=1")
            lan.display=GTK
            admin=lan.add("workstation.img",2)
            tenant=lan.add("workstation.img",6)
            lan.until("MallShell secure",[admin,tenant])
            login(lan,admin,rows[0])
            login(lan,tenant,rows[4])
            lan.until("manual=0 enabled=1",[admin])
            lan.until("state device=116 ",[admin])
            assert re.search(r"device=116 .*incident=[1-9]",admin.log())
            ui=Screen(lan,tenant)
            ui.nav(9)
            assert bytes.fromhex("fbbf24") in region(ui.capture("mixed-replay"),1090,335,130,42)
    assert inspect(root/"1.raw").startswith(data)
    print("PASS mixed recovery, signed-in state, alerts, schedules, energy, stock and audit prefix")


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    with tempfile.TemporaryDirectory() as tmp,desktop(Path(tmp)):
        cycle(Path(tmp))
