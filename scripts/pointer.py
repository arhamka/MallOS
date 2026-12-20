"""Drive QEMU's GTK input path on an isolated X11 desktop and check guest pixels."""
import os
from pathlib import Path
import re
import tempfile

from desktop import desktop, host_pointer, mouse
from gui import LAN, color, count, issue, keys, pause, region, shot
from qemu import GTK


def window(node):
    return mouse("search", "--onlyvisible", "--pid", node.vm.pid,
                 "--name", "MallOS").splitlines()[-1]


def geometry(win):
    info = dict(line.split("=") for line in mouse("getwindowgeometry", "--shell", win).splitlines())
    return int(info["WIDTH"]), int(info["HEIGHT"])


def check(lan, node, win, fullscreen):
    mode = "fullscreen" if fullscreen else "window"
    if fullscreen:
        mouse("key", "ctrl+alt+f")
        pause(lan, .5)
    w, h = geometry(win)
    assert (w,h) == ((1600,900) if fullscreen else (1280,720)), (w,h)

    def move(x,y):
        # First physical pixel in the requested guest pixel, including the last column/row.
        mouse("mousemove", "--window", win, (x*w+1279)//1280, (y*h+719)//720)
        pause(lan, .05)

    def capture(name):
        data = shot(lan, node, f"pointer-{mode}-{name}")
        assert not host_pointer()[2], "Second cursor visible"
        return data

    # Check the tip, the inward-facing arrow, and restoration of the entire screen.
    points = [(880,370),(920,380),(640,360),(0,0),(1279,0),(1279,719),(0,719),
              (640,0),(1279,360),(640,719),(0,360),(1271,702),(1272,703),(880,370)]
    for i,(x,y) in enumerate(points):
        move(x,y)
        data = capture(str(i))
        color(data,x,y,"7affed")
        color(data,x + (2 if x <= 1271 else -2),y + (8 if y <= 702 else -8),"ffffff")
        if i == 0:
            first = data
    assert first == data, "Unrestored cursor pixels"
    print(f"PASS GTK {mode} {w}x{h}, centre, corners, edges, tip, restoration and hidden host",flush=True)

    user,password = (lan.root/"accounts.txt").read_text().splitlines()[0].split()
    mouse("click",1)
    color(capture("focus"),675,365,"14b8a6")
    move(700,280)
    mouse("click",1)
    keys(lan,node,*"wrong")
    move(691,280)
    mouse("mousedown",1)
    move(790,280)
    selected = capture("select")
    assert bytes.fromhex("23546a") in region(selected,694,273,40,16)
    mouse("mouseup",1)
    keys(lan,node,*user)
    move(700,375)
    mouse("click",1)
    keys(lan,node,*password)
    masked = capture("mask")
    for i in range(len(password)):
        color(masked,695+13*i,373,"e6edf7")
    move(810,450)
    mouse("mousedown",1)
    color(capture("press"),719,441,"0d9488")
    move(1075,450)
    mouse("mouseup",1)
    color(capture("cancel"),719,441,"14b8a6")
    prior = int(fullscreen)
    assert node.log().count("MallShell authenticated") == prior
    move(1074,450)
    mouse("click",1)
    count(lan,node,"MallShell synchronized",prior+1)
    assert node.log().count("MallShell authenticated role=1") == prior+1
    for x,y in [(65,262),(1121,38),(1240,38)]:
        move(x,y)
        mouse("click",1)
    color(capture("outside"),18,152,"14b8a6")
    assert node.log().count("MallShell logged out") == prior
    move(1122,38)
    mouse("mousedown",1)
    color(capture("logout"),1130,26,"0d9488")
    mouse("mouseup",1)
    count(lan,node,"MallShell logged out",prior+1)
    color(capture("return"),675,270,"14b8a6")
    print(f"PASS {mode} field focus, drag, replacement, mask, button boundaries, login and navigation",flush=True)


def run(lan):
    issue(lan.root,2)
    lan.add("server.img")
    lan.until("Core listening")
    lan.display = GTK
    os.environ["POINTER"] = "absolute"
    node = lan.add("workstation.img")
    lan.until("MallShell secure",[node])
    assert "INPUT VMMouse absolute" in node.log()
    win = window(node)
    mouse("mousemove",5,5)
    pause(lan,.2)
    assert host_pointer()[2], "No host cursor on desktop"
    check(lan,node,win,False)
    check(lan,node,win,True)
    drops = re.findall(r"pointer=([0-9]+) dropped=([0-9]+)",node.log())
    assert drops and int(drops[-1][0]) > 30 and all(d == "0" for _,d in drops)
    mouse("key","ctrl+alt+f")
    pause(lan,.5)
    assert geometry(win)==(1280,720)

    os.environ["POINTER"] = "ps2"
    fallback = lan.add("workstation.img")
    lan.until("MallShell secure",[fallback])
    assert "INPUT PS/2 relative" in fallback.log()
    win = window(fallback)
    mouse("windowactivate","--sync",win)
    mouse("mousemove","--window",win,880,370)
    color(shot(lan,fallback,"pointer-relative"),640,360,"7affed")
    assert host_pointer()[2]
    mouse("click",1)
    pause(lan,.15)
    assert not host_pointer()[2]
    mouse("mousemove","--window",win,920,380)
    color(shot(lan,fallback,"pointer-grab"),680,370,"7affed")
    assert not host_pointer()[2]
    print("PASS PS/2 capture, hidden host and relative motion (+40,+10)",flush=True)


if __name__=="__main__":
    with tempfile.TemporaryDirectory() as tmp, desktop(Path(tmp)), LAN(Path(tmp),120,"pointer-") as lan:
        run(lan)
