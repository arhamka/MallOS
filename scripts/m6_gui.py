"""Drive actual 1280x720 MallShell windows on a dedicated X server."""
import os
import sys
import tempfile
from pathlib import Path
from desktop import desktop,mouse
from gui import LAN,pause,region,shot,keys
from mall import facilities
from mall_sync import login
from pointer import geometry
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


class Screen:
    def __init__(self,lan,node):
        self.lan=lan
        self.node=node
        self.win=mouse("search","--onlyvisible","--name",f"MallOS-workstation-{node.id}")
        assert mouse("getwindowpid",self.win)==str(node.vm.pid)
        mouse("windowraise",self.win,"windowfocus","--sync",self.win)

    def click(self,x,y):
        w,h=geometry(self.win)
        mouse("mousemove","--window",self.win,(x*w+1279)//1280,(y*h+719)//720)
        pause(self.lan,.09)
        mouse("click",1)
        pause(self.lan,.23)

    def nav(self,page):
        role=int(self.node.log().split("MallShell authenticated role=")[-1][0])
        order={1:[0,1,2,3,4,5,6,7,8,10,11],2:[0,1,2,3,4,5,6,7,8,10],
               3:[0,1,2,3,4,5,8,10],4:[0,1,3,4,5,6,7,8,10],5:[0,1,5,9,10]}
        i=order[role].index(page)
        self.click(90,150+55*i if i<=6 else 480+44*(i-6))
        assert f"Center page={page} " in self.node.log()

    def capture(self,name):
        return shot(self.lan,self.node,"m6-"+name)


def energy(ui,core,sim):
    lan=ui.lan
    ui.nav(6)
    lan.until("Energy bucket=2 mask=255",[core])
    pause(lan,2)
    initial=ui.capture("energy")
    assert bytes.fromhex("5eead4") in region(initial,728,356,490,132)
    ui.click(860,165)
    bars=ui.capture("history")
    assert region(initial,728,356,490,132)!=region(bars,728,356,490,132)
    ui.click(277,165)
    ui.click(689,165)
    assert region(bars,248,450,360,190)!=region(ui.capture("energy-floor"),248,450,360,190)
    sim.change("peak",116)
    lan.until("state device=116 ",[ui.node])
    lan.until("health=1 bits=2 incident=",[ui.node])
    alarm=ui.capture("abnormal")
    assert bytes.fromhex("ff797c") in region(alarm,494,342,135,38)
    sim.change("offline",116)
    lan.until("device=116 event=20 health=3",[core])
    pause(lan,2)
    missing=ui.capture("energy-offline")
    assert region(alarm,376,342,240,38)!=region(missing,376,342,240,38)
    sim.change("online",116)
    sim.change("normal",116)
    pause(lan,2)
    ui.click(1090,635)
    assert "Center page=1 selection=116" in ui.node.log()
    print("PASS energy history, chart, filters, abnormal, offline and map",flush=True)


def controls(ui,core,sim,observer):
    lan=ui.lan
    ui.nav(7)
    ui.capture("lighting")
    ui.click(824,410)  # 25% preset changes the draft only
    ui.click(1202,365)
    ui.click(702,365)
    ui.click(912,365)
    ui.capture("brightness")
    ui.click(1110,329)
    assert "confirmation device=117 op=29" in ui.node.log()
    ui.click(485,400)
    assert not sim.commands
    ui.click(1110,329)
    ui.click(755,400)
    lan.until("health=1 bits=42 incident=",[ui.node,observer])
    assert [(i,v) for i,_,v in sim.commands]==[(117,42)]
    lan.until("manual=1 enabled=0",[ui.node])
    ui.click(1090,461)
    ui.click(888,424)
    ui.capture("schedule")
    ui.click(962,605)
    assert "confirmation device=117 op=31" in ui.node.log()
    ui.click(755,400)
    lan.until("manual=0 enabled=1",[ui.node,observer])
    lan.until("Timer zone=117 ",[core])
    lan.until("level=0 error=0",[core])
    lan.until("bits=0 incident=0 stage=0 outcome=2",[observer])
    assert [v for i,_,v in sim.commands if i==117]==[42,42,0]
    ui.nav(8)
    ui.click(1170,373)
    ui.capture("pa")
    ui.click(830,430)
    assert "confirmation device=118 op=30" in ui.node.log()
    ui.click(755,400)
    lan.until("health=1 bits=10 incident=",[ui.node,observer])
    ui.capture("announcement")
    lan.until("device=118 event=20 health=1 bits=0 incident=0 stage=0 outcome=2",[core])
    pause(lan,1.3)
    ui.capture("pa-history")
    assert [(i,v) for i,_,v in sim.commands if i==118]==[(118,2)]
    print("PASS native preset/slider review, cancel, exact 42%, schedule, two UTC events, PA template, playback and observer",flush=True)


def inventory(ui,observer,manager):
    lan=ui.lan
    readers=[ui.node,observer]
    lan.until("Inventory synced unit=1 products=3",readers)
    ui.nav(9)
    original=ui.capture("inventory")
    assert bytes.fromhex("fbbf24") in region(original,808,382,70,38)
    assert bytes.fromhex("ff797c") in region(original,806,422,74,38)
    def type_in(x,y,text,erase=0):
        ui.click(x,y)
        keys(lan,ui.node,*(["backspace"]*erase),*text)
    def submit(op,action):
        ui.click(1020,608)
        assert f"op={op}" in ui.node.log()
        ui.click(767,401)
        lan.until(f"action={action}\n",[ui.node,observer])
        pause(lan,1.1)
    ui.click(1056,260)
    ui.capture("inventory-add")
    type_in(410,285,"new1")
    type_in(720,285,"satchel")
    type_in(419,384,"25000")
    type_in(1050,384,"10",1)
    submit(39,33)
    ui.click(365,480)
    ui.click(982,417)
    type_in(713,388,"4",1)
    submit(40,34)
    ui.click(1137,415)
    ui.click(608,360)
    type_in(440,466,"6")
    ui.capture("stock-adjust")
    submit(42,36)
    low=ui.capture("low-stock")
    assert bytes.fromhex("fbbf24") in region(low,1090,335,135,40)
    ui.click(1144,416)
    type_in(450,462,"5")
    submit(41,35)
    assert bytes.fromhex("22c55e") in region(ui.capture("replenished"),1090,335,135,40)
    ui.click(352,265)
    keys(lan,ui.node,*"satchel")
    assert "search length=7" in ui.node.log()
    ui.capture("inventory-search")
    ui.nav(10)
    ui.capture("stock-report")
    ui.click(357,164)
    ui.capture("shortages-report")
    ui.click(357,164)
    ui.capture("movement-report")
    assert "Report kind=12" in ui.node.log()
    ui.nav(5)
    ui.capture("directory")
    ui.click(980,554)
    type_in(933,295,"desk",25)
    submit(36,32)
    ui.capture("directory-edited")
    for op in (33,34,35,36):
        assert f"action={op}\n" not in manager.log()
    assert "Inventory synced" not in manager.log()
    print("PASS inventory create, edit, low and replenished, scoped multi-session delivery, search and directory edit",flush=True)


def reports(ui,core,sim):
    lan=ui.lan
    sim.change("loss",10)
    lan.until("device=10 event=21",[core])
    sim.change("peak",116)
    lan.until("device=116 event=21",[core])
    ui.nav(10)
    pause(lan,2)
    ui.capture("operations")
    def cycle(kind):
        ui.click(346,168)
        assert f"Report kind={kind}\n" in ui.node.log()
    cycle(1)
    all_devices=ui.capture("availability")
    ui.click(720,166)
    floor=ui.capture("availability-floor")
    assert region(all_devices,930,321,279,295)!=region(floor,930,321,279,295) or region(all_devices,232,201,154,42)!=region(floor,232,201,154,42)
    ui.click(872,165)
    empty=ui.capture("no-data")
    assert bytes.fromhex("14b8a6") not in region(empty,935,325,270,290)
    cycle(2)
    ui.click(1120,166)
    ui.capture("cctv-report")
    cycle(3)
    cycle(4)
    ui.click(1100,219)
    ui.click(1100,219)
    incident=ui.capture("incidents-report")
    assert bytes.fromhex("fbbf24") in region(incident,576,304,200,136)
    cycle(5)
    ui.click(558,165)
    ui.capture("power-report")
    for i in range(6,10):
        cycle(i)
    ui.capture("stations-report")
    print("PASS report switching, area, missing data, device, severity and time controls",flush=True)


def layers(ui,core,sim):
    ui.nav(1)
    ui.click(352,349)
    assert "select=116 kind=7 zoom=1" in ui.node.log()
    ui.capture("map")
    for n in range(1,5):
        ui.click(1108,167)
        assert f"Map layer={n}" in ui.node.log()
    ui.click(907,649)
    ui.click(1064,649)
    ui.click(297,488)
    assert "select=116 kind=7 zoom=2" in ui.node.log()
    ui.capture("map-zoom")
    ui.click(907,649)
    ui.click(1108,167)
    ui.click(582,349)
    assert "select=117 kind=8 zoom=1" in ui.node.log()
    ui.click(1108,167)
    ui.click(812,349)
    assert "select=118 kind=9 zoom=1" in ui.node.log()
    sim.change("peak",116)
    ui.lan.until("device=116 event=21",[core])
    ui.lan.until("source=116 action=21",[ui.node])
    ui.click(1108,167)
    pause(ui.lan,.7)
    alert=ui.capture("map-incidents")
    assert bytes.fromhex("ff797c") in region(alert,334,334,37,32)
    ui.click(352,349)
    ui.click(1075,561)
    assert "Center page=6 selection=116" in ui.node.log()
    ui.nav(5)
    ui.click(412,327)
    mouse("click",5)
    pause(ui.lan,.5)
    assert "Center scroll page=5 offset=7" in ui.node.log()
    keys(ui.lan,ui.node,"pgup")
    pause(ui.lan,.25)
    assert "Center scroll page=5 offset=0" in ui.node.log()
    print("PASS selectable layers, energy, lighting, PA and fault hit testing, zoom, pan, details and scrolling",flush=True)


def dashboard_test(root):
    issue(root,5)
    prepare(root,rows=facilities())
    rows=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,210,"dashboards-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            clients=[lan.add("workstation.img") for _ in range(4)]
            lan.display=GTK
            admin=lan.add("workstation.img")
            lan.until("MallShell secure",clients+[admin])
            for i,node in enumerate(clients,1):
                login(lan,node,rows[i])
            login(lan,admin,rows[0])
            lan.until("online=5 sessions=5 stale=0",[core])
            screens=set()
            for node,title in zip([admin]+clients,("admin","manager","security","facilities","tenant"),strict=True):
                image=shot(lan,node,"m6-dashboard-"+title)
                screens.add(region(image,230,145,990,239))
            assert len(screens)>=4
            ui=Screen(lan,admin)
            ui.nav(11)
            lan.until("Registry entries=11",[admin])
            ui.capture("accounts")
            ui.click(797,169)
            lan.until("Admin read record=",[admin])
            ui.capture("audit")
            ui.click(568,170)
            ui.capture("stations")
            ui.click(968,611)
            ui.click(345,271)
            ui.click(419,443)
            keys(lan,admin,*rows[0].split()[1])
            ui.click(896,573)
            lan.until("Registry node=2 enabled=0",[core])
            lan.until("MallShell offline",[clients[0]])
            pause(lan,2)
            ui.click(963,611)
            ui.click(341,271)
            ui.click(419,443)
            keys(lan,admin,*rows[0].split()[1])
            ui.click(890,570)
            lan.until("Registry node=2 enabled=1",[core])
            ui.click(327,169)
            ui.click(351,384)  # Security account
            ui.click(963,611)
            ui.click(341,271)
            ui.click(419,443)
            keys(lan,admin,*rows[0].split()[1])
            ui.click(896,573)
            lan.until("MallShell revoked",[clients[1]])
            assert all(rows[0].split()[1] not in n.log() for n in lan.nodes)
            assert not any("state device=" in n.log() for n in clients[3:])
            print("PASS six VMs, five dashboard captures, privileged audit, live revocation, re-enrollment and account disable",flush=True)


def run(root,scenario):
    if scenario=="dashboards":
        return dashboard_test(root)
    issue(root,3)
    prepare(root,rows=facilities())
    accounts=(root/"accounts.txt").read_text().splitlines()
    with LAN(root,180,"m6-"+scenario+"-") as lan:
        core=lan.add("server.img")
        lan.until("Core listening")
        with Simulator(root,.25) as sim:
            lan.until("device=139 event=20 health=1")
            if scenario=="inventory":
                observer=lan.add("workstation.img")
                manager=lan.add("workstation.img")
                lan.until("MallShell secure",[observer,manager])
                login(lan,observer,accounts[4])
                login(lan,manager,accounts[1])
            if scenario=="controls":
                observer=lan.add("workstation.img")
                lan.until("MallShell secure",[observer])
                login(lan,observer,accounts[1])
            lan.display=GTK
            node=lan.add("workstation.img")
            lan.until("MallShell secure",[node])
            login(lan,node,accounts[0 if scenario in ("controls","reports","layers") else 4 if scenario=="inventory" else 3])
            ui=Screen(lan,node)
            if scenario=="layers":
                layers(ui,core,sim)
            elif scenario=="reports":
                reports(ui,core,sim)
            elif scenario=="inventory":
                inventory(ui,observer,manager)
            elif scenario=="controls":
                controls(ui,core,sim,observer)
            else:
                assert scenario=="energy"
                energy(ui,core,sim)
            assert "MallShell offline" not in node.log() and "PANIC" not in core.log()


if __name__=="__main__":
    os.environ["POINTER"]="absolute"
    with tempfile.TemporaryDirectory() as tmp, desktop(Path(tmp)):
        run(Path(tmp),sys.argv[1] if len(sys.argv)>1 else "energy")
