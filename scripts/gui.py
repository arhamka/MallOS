"""Drive real MallShell images through PS/2 and inspect QEMU framebuffers."""
import os
from pathlib import Path
import re
import tempfile
import time

from lan import LAN
from provision import issue

evidence = Path("build/evidence")/os.getenv("ACCEL","auto")
evidence.mkdir(exist_ok=True, parents=True)


def pause(lan, seconds):
    end = time.monotonic()+seconds
    while time.monotonic() < end:
        lan.pump()


def shot(lan,node,name):
    pause(lan,.22)
    ppm = lan.root/(name+".ppm")
    png = lan.root/(name+".png")
    node.monitor(f"screendump {ppm}")
    node.monitor(f"screendump {png} -f png")
    while not png.exists() or not png.read_bytes().endswith(b"IEND\xaeB\x60\x82"):
        lan.pump()
    head,dims,maxval,data = ppm.read_bytes().split(b"\n",3)
    assert (head,dims,maxval)==(b"P6",b"1280 720",b"255") and len(data)==1280*720*3
    (evidence/png.name).write_bytes(png.read_bytes())
    return data


def region(data,x,y,w,h):
    return b"".join(data[(j*1280+x)*3:(j*1280+x+w)*3] for j in range(y,y+h))


def color(data,x,y,value):
    assert region(data,x,y,1,1).hex()==value, (x,y, region(data,x,y,1,1).hex())


def keys(lan,n,*codes):
    for code in codes:
        n.monitor(f"sendkey {code} 20")
        pause(lan,.066)


def count(lan,node,marker,n):
    while node.log().count(marker) < n:
        lan.pump()


def run(lan):
    issue(lan.root,5,idle=28)
    accounts = [row.split() for row in (lan.root/"accounts.txt").read_text().splitlines()]
    server = lan.add("server.img")
    lan.until("Core listening")
    nodes = [lan.add("workstation.img") for _ in range(5)]
    lan.until("MallShell secure",nodes)
    admin,manager,security,facilities,tenant = nodes
    login = shot(lan,admin,"login")
    color(login,1050,37,"30d158")
    keys(lan,admin,*accounts[0][0],"tab","w","r","o","n","g")
    masked = shot(lan,admin,"masked")
    for i in range(5):
        color(masked,695+13*i,373,"f5f5f7")
    keys(lan,admin,"ret")
    lan.until("Login rejected",[admin])
    bad = shot(lan,admin,"denied")
    assert bytes.fromhex("ffb340") in region(bad,675,492,390,29)
    print("PASS secure login form, password masks and denial",flush=True)
    def enter(i):
        user,password = accounts[i]
        n = nodes[i]
        prior = n.log().count("MallShell synchronized")
        keys(lan,n,"esc",*user,"tab",*password)
        start = time.monotonic()
        keys(lan,n,"ret")
        count(lan,n,"MallShell synchronized",prior+1)
        if n == tenant:
            lan.until("source=6 action=8",[admin])
            pixels = shot(lan,admin,"activity")
            assert bytes.fromhex("d6d6df") in region(pixels,348,433+4*49,100,28)
            elapsed = time.monotonic()-start
            print(f"Tenant submit to remote activity capture {elapsed:.2f}s",flush=True)
            assert elapsed < 2
        assert f"MallShell authenticated role={i+1}" in n.log() and "action=8" in n.log()
    nav = set()
    for i,node in enumerate(nodes):
        enter(i)
        data = shot(lan,node,accounts[i][0])
        nav.add(region(data,28,250,225,350))
        color(data,18,152,"60afff")
        color(data,1080,349,"30d158")
        assert bytes.fromhex("d6d6df") in region(data,348,433,100,28)
    assert len(nav)==5 and "Core concurrent=5" in server.log()
    assert "source=6 action=8" in admin.log()
    lan.until("secure=5 enrolled=5 online=5 sessions=5 stale=0 success=5 failures=1",[server])
    stats = shot(lan,server,"server")
    color(stats,855,51,"30d158")
    sample = re.search(r"sessions=5 .*records=(\d+) rx=(\d+) tx=(\d+) free=(\d+)",server.log())
    assert sample and min(map(int,sample.groups())) > 0
    print("PASS five native roles, distinct access lists and remote events",flush=True)
    # Drop frames while carrier remains present, then remove the carrier.
    lan.filter = lambda n,p: n != admin and p[:6] != bytes.fromhex("5254004d3402")
    lan.until("MallShell stale",[admin])
    stale = shot(lan,admin,"stale")
    color(stale,1080,349,"ffb340")
    admin.monitor("set_link nic off")
    keys(lan,tenant,"esc")
    lan.until("MallShell logged out",[tenant])
    lan.until("MallShell offline",[admin])
    offline = shot(lan,admin,"offline")
    color(offline,1050,37,"9999a3")
    keys(lan,admin,"esc","a","b")
    typing = shot(lan,admin,"offline-edit")
    assert region(typing,689,270,160,26)!=region(offline,689,270,160,26)
    lan.until("Core offline node=2",[server])
    lan.filter = lambda n,p: True
    admin.monitor("set_link nic on")
    count(lan,admin,"MallShell secure",2)
    assert admin.log().count("MallShell authenticated")==1
    shot(lan,admin,"reconnected")
    enter(0)
    after = admin.log().split("MallShell authenticated role=1")[-1]
    assert "source=6 action=10" in after
    ids = list(map(int,re.findall(r"MallShell event=(\d+)",admin.log())))
    assert ids==sorted(set(ids))
    shot(lan,admin,"recovered")
    print("PASS stale, offline input, reconnect, reauthentication and missed logout",flush=True)
    for cmd in ["mouse_move 108 -64"]*5+["mouse_button 1","mouse_button 0"]:
        admin.monitor(cmd)
        pause(lan,.12)
    lan.until("MallShell logged out",[admin])
    color(shot(lan,admin,"logout"),675,270,"60afff")
    lan.until("MallShell expired",[facilities])
    color(shot(lan,facilities,"expired"),675,270,"60afff")
    for n in lan.nodes:
        assert not any(pwd in n.log() for _,pwd in accounts)
        assert "MallShell exited" not in n.log()
    print("PASS keyboard logout, mouse logout and expiration",flush=True)


def unknown(lan):
    issue(lan.root,1,scenario="unknown")
    server = lan.add("server.img")
    lan.until("Core listening")
    node = lan.add("workstation.img")
    lan.until("MallShell enrollment not accepted",[node])
    data = shot(lan,node,"unenrolled")
    color(data,1050,37,"9999a3")
    assert "MallShell secure" not in node.log() and "Core online" not in server.log()
    print("PASS unknown workstation refused")


if __name__ == "__main__":
    for fn in (run,unknown):
        with tempfile.TemporaryDirectory() as tmp, LAN(Path(tmp),150,"gui-"+fn.__name__+"-") as network:
            fn(network)
