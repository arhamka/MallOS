"""Private X11 test screen. Never inject input into the operator's display."""
from contextlib import contextmanager, ExitStack
import ctypes as c
import os
import select
import secrets
import subprocess
import time


def run(*args):
    return subprocess.check_output(args,timeout=5,text=True).strip()


def mouse(*args):
    return run("xdotool",*map(str,args))


def stop(process):
    process.terminate()
    try:
        process.wait(timeout=3)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait(timeout=3)


@contextmanager
def desktop(root, size="1600x900"):
    display = ":"+str(1000+secrets.randbelow(20000))
    auth = root/"Xauthority"
    auth.touch(mode=0o600)
    old = os.environ.copy()
    with ExitStack() as stack:
        stack.callback(os.environ.update,old)
        stack.callback(os.environ.clear)
        os.environ.update(HOME=str(root), XDG_RUNTIME_DIR=str(root), XAUTHORITY=str(auth),
                          DISPLAY=display, GDK_BACKEND="x11", GDK_SCALE="1", NO_AT_BRIDGE="1",
                          GTK_CSD="0", DBUS_SESSION_BUS_ADDRESS="disabled:")
        os.environ.pop("WAYLAND_DISPLAY",None)
        subprocess.run(["xauth","-q"],input=f"add {display} . {secrets.token_hex(16)}\n",
                       text=True,check=True,timeout=5)
        errors = stack.enter_context((root/"x11.log").open("w"))
        def start(*args,**kwargs):
            p = subprocess.Popen(args,stdout=subprocess.DEVNULL,stderr=errors,**kwargs)
            stack.callback(stop,p)
            return p
        # Ask Xvfb itself to signal readiness. A failed startup must never
        # fall through to a different display, even if a number was in use.
        read,write = os.pipe()
        try:
            server = start(os.environ.get("XVFB","Xvfb"),display,"-displayfd",str(write),
                           "-screen","0",size+"x24","-nolisten","tcp","-nolisten","unix",
                           "-auth",str(auth),"-noreset",pass_fds=(write,))
            if not select.select([read],[],[],5)[0] or os.read(read,64).strip()!=display[1:].encode():
                raise RuntimeError((root/"x11.log").read_text()[-800:])
        finally:
            os.close(read)
            os.close(write)
        wm = start("openbox","--sm-disable")
        time.sleep(.35)
        if server.poll() is not None or wm.poll() is not None:
            raise RuntimeError((root/"x11.log").read_text()[-800:])
        assert mouse("getdisplaygeometry")==size.replace("x"," ")
        yield


def host_pointer():
    class Cursor(c.Structure):
        _fields_ = [(key,c.c_ushort) for key in ("x","y","w","h","hot_x","hot_y")] + [
                    ("serial",c.c_ulong),("pixels",c.POINTER(c.c_ulong))]
    x = c.CDLL("libX11.so.6")
    fixes = c.CDLL("libXfixes.so.3")
    x.XOpenDisplay.restype = c.c_void_p
    d = c.c_void_p(x.XOpenDisplay(None))
    assert d.value
    fixes.XFixesGetCursorImage.restype = c.POINTER(Cursor)
    cursor = fixes.XFixesGetCursorImage(d)
    try:
        image = cursor.contents
        return image.x,image.y,any(v >> 24 for v in image.pixels[:image.w*image.h])
    finally:
        x.XFree(cursor)
        x.XCloseDisplay(d)
