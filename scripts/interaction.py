"""Exercise the production workstation through the QEMU monitor."""
from pathlib import Path
import re
import time

ACCENT = "60afff"
TEXT = "f5f5f7"


def interact(vm, serial, deadline):
    def command(line, pause=0.07):
        if time.monotonic() >= deadline:
            raise TimeoutError(f"Deadline at {line}")
        vm.stdin.write((line+"\n").encode())
        vm.stdin.flush()
        time.sleep(pause)

    def keys(*names):
        for key in names:
            command(f"sendkey {key} 20")

    def shot(name):
        ppm = Path("build") / (name + ".ppm")
        png = ppm.with_suffix(".png")
        for file in (ppm, png):
            file.unlink(missing_ok=True)
        command(f"screendump {ppm}", 0)
        command(f"screendump {png} -f png", 0.05)
        while time.monotonic() < deadline:
            if png.exists() and png.read_bytes().endswith(b"IEND\xaeB\x60\x82"):
                header, dims, maximum, data = ppm.read_bytes().split(b"\n",3)
                if (header,dims,maximum)!=(b"P6",b"1280 720",b"255") or len(data)!=1280*720*3:
                    raise RuntimeError("Incomplete capture")
                ppm.unlink()
                return data
            time.sleep(0.02)
        raise TimeoutError("Missing capture "+name)

    def region(data,x,y,w,h):
        return b"".join(data[(j*1280+x)*3:(j*1280+x+w)*3] for j in range(y,y+h))

    def pixel(data,x,y,c):
        got=region(data,x,y,1,1).hex()
        if got!=c:
            raise RuntimeError(f"Expected {c} at {x},{y}, got {got}")

    def verify(condition, name):
        if not condition:
            raise RuntimeError("Workstation verification failed for "+name)

    initial=shot("login")
    pixel(initial,675,270,ACCENT)
    pixel(initial,720,441,"68b2fe")
    pixel(initial,900,615,"131315")
    pixel(initial,44,30,"f5f5f7")
    pixel(initial,890,37,"30d158")
    pixel(initial,1050,37,"9999a3")
    keys("shift-tab","ret")
    empty=shot("empty")
    verify(bytes.fromhex("ffb340") in region(empty,675,492,390,29),"missing fields warning")
    keys("a","c","left","b","right","backspace")
    edit=shot("edited")
    keys("esc","a","b")
    verify(shot("typed")==edit,"cursor insertion and backspace")
    verify(region(initial,688,270,170,26)!=region(edit,688,270,170,26),"username pixels")
    keys("tab","b","x","y")
    masked=shot("masked")
    pixel(masked,675,365,ACCENT)
    for i in range(3):
        pixel(masked,695+13*i,373,TEXT)
    keys("backspace","z")
    verify(shot("different")==masked,"equal-length password masks")
    # Relative pointer begins at 640,360. Only use the synthetic mask fixture.
    command("mouse_move 410 10")
    command("mouse_button 1")
    shown=shot("reveal-test")
    verify(region(shown,693,362,45,24)!=region(masked,693,362,45,24),"held eye")
    command("mouse_button 0")
    verify(region(shot("hidden"),693,362,45,24)==region(masked,693,362,45,24),"eye release")
    command("mouse_move -190 90")
    command("mouse_button 1")
    pixel(shot("pressed"),719,441,"4794e0")
    command("mouse_button 0")
    denied=shot("unavailable")
    verify(bytes.fromhex("ffb340") in region(denied,675,492,390,29),"M4 response")
    verify(region(denied,695,372,36,5)!=region(masked,695,372,36,5),"secret cleared")
    command("mouse_move 0 -180")
    command("mouse_button 1")
    command("mouse_button 0")
    pixel(shot("refocus"),675,270,ACCENT)
    for _ in range(6):
        keys("esc","a","tab","c","tab","ret")
    keys("esc")
    time.sleep(0.6)
    log=serial.read_text(errors="replace")
    verify(log.count("Login unavailable")==7 and log.count("Login incomplete")==1,"button events")
    records=[dict((k,int(v)) for k,v in re.findall(r"(\w+)=(\d+)",line))
             for line in log.splitlines() if "SERVICES " in line and "backbuffer=3686400" in line]
    verify(len(records)>=2,"service samples")
    end=records[-1]
    verify(end["keys"]>=100 and end["pointer"]>=6 and not end["dropped"],"input counters")
    verify(end["paints"]>100 and end["apps"]==1 and end["descriptors"]==0,"paint and process state")
    verify(all(r["free"]==end["free"] and r["heap"]==end["heap"] for r in records),"stable resources")
    print(f'PASS focus, editing, masking, click, keyboard and validation '
          f'({end["keys"]} key events, {end["pointer"]} mouse events, {end["paints"]} paints)')
