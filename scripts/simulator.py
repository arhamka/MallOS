"""Tideway field simulator. No arbitrary destination or real device APIs."""
import argparse
import hmac
import json
from pathlib import Path
import select
import socket
import struct
import threading
import time
from mall import CAMERA, DOOR, HEADER, PLACE, METER, LIGHT, SPEAKER

WIRE = struct.Struct("<8I192s")
CONTROLS = {"loss","normal","forced","held","offline","online","fail","timeout","stop","peak","warning","invalid","reset","duplicate","backwards"}


def pixels(device, serial):
    # Packed 4-bit colour bars with a moving white calibration stripe.
    def at(x,y):
        return 15 if (x+serial)%24<2 else 1+(device+x//4+4*(y//4))%14
    return bytes(at(x,y)*16+at(x+1,y) for y in range(16) for x in range(0,24,2))


class Simulator(threading.Thread):
    def __init__(self,root,interval=1,negative=False,peak=16500,deterministic=False):
        super().__init__()
        self.root=root
        self.interval=interval
        self.negative=negative
        self.done=threading.Event()
        data=(root/"mall.bin").read_bytes()
        self.devices={r[0]:r[1] for r in PLACE.iter_unpack(data[HEADER.size:]) if r[1] in (CAMERA,DOOR,METER,LIGHT,SPEAKER)}
        if not 1<=peak<=100000:
            raise ValueError("Peak must be 1..100000 W")
        self.peak=peak
        self.deterministic=deterministic
        self.source={}
        self.origin=time.monotonic_ns()
        self.state={i:0 for i in self.devices}
        self.last={}
        self.playback={}
        self.disabled=set()
        self.mode={}
        self.commands=[]
        self.key=(root/"gateway.key").read_bytes()
        self.port=int((root/"device.ports").read_text().split()[0])
        self.error=None

    def log(self,event,device=0,**values):
        with (self.root/"simulator.log").open("a") as out:
            print(json.dumps(dict(time=time.time(),event=event,device=device,**values)),file=out)

    def change(self,action,i):
        if action not in CONTROLS or i not in self.devices:
            raise ValueError("Unknown scenario or anchor")
        if action=="stop":
            self.done.set()
        elif action=="offline":
            self.disabled.add(i)
        elif action=="online":
            self.disabled.discard(i)
        elif action=="reset":
            self.source[i]=(self.source.get(i,(1,0))[0]+1,0)
        elif action in ("timeout","fail","peak","warning","invalid","duplicate","backwards"):
            self.mode[i]=action
        else:
            self.mode.pop(i,None)
            if self.devices[i] in (CAMERA,DOOR):
                self.state[i]={"normal":self.state[i]&2,"loss":1,"forced":5,"held":9}[action]
        self.log(action,i)

    def mac(self,i,data):
        key=hmac.digest(self.key,struct.pack("<I",i),"sha256")
        return hmac.digest(key,self.nonce+data,"sha256")

    def report(self,i,request=0,result=0,length=None):
        self.serial[i]=seq=self.serial.get(i,0)+1
        bits=self.state.get(i,0)
        if i in self.playback:
            template,start=self.playback[i]
            elapsed=time.monotonic()-start
            if elapsed>=5:
                del self.playback[i]
                self.log("complete",i,template=template)
                bits=self.state[i]=0
            elif elapsed>=2:
                bits=self.state[i]=template+8
        image=pixels(i,seq) if self.devices.get(i)==CAMERA and not bits else b""
        if self.devices.get(i)==METER:
            epoch,prior=self.source.get(i,(1,0))
            ms=prior+250 if self.deterministic else (time.monotonic_ns()-self.origin)//1000000+1
            if ms>=2**32:
                self.origin=time.monotonic_ns()
                self.source={j:(e+1,0) for j,(e,_) in self.source.items()}
                epoch,ms=epoch+1,1
            mode=self.mode.get(i)
            if mode in ("duplicate","backwards"):
                ms=max(0,prior-int(mode=="backwards"))
            else:
                self.source[i]=(epoch,ms)
            area=(i-116)//3
            profile=4000+area*420+(0 if self.deterministic else (ms//1000*37+i*11)%750)
            bits={"invalid":0xffffffff,"peak":self.peak,"warning":9400}.get(mode,profile)
            image=struct.pack("<II",epoch,ms)
        data=WIRE.pack(1,i,seq,bits,request,result,len(image) if length is None else length,0,image)
        return data+self.mac(i,data)

    def execute(self,p):
        version,i,serial,value,req,result,size,direction,_=WIRE.unpack(p[:224])
        kind=self.devices.get(i)
        valid=(kind==DOOR and value<=1 or kind==LIGHT and value<=100 or kind==SPEAKER and 1<=value<=5)
        if (version!=1 or not valid or direction!=1 or not req or
                not serial or result or size or any(p[32:224]) or not hmac.compare_digest(self.mac(i,p[:224]),p[224:])):
            raise ValueError("Bad command")
        if i in self.disabled or req<=self.last.get(i,0):
            return
        self.last[i]=req
        self.commands.append((i,req,value))
        self.log("command",i,request=req,value=value)
        if self.mode.get(i)=="timeout":
            return
        ok=self.mode.get(i)!="fail" and not (kind==DOOR and self.state[i]&1) and i not in self.playback
        if ok:
            self.state[i]=value*2 if kind==DOOR else value
            if kind==SPEAKER:
                self.playback[i]=(value,time.monotonic())
                self.log("playing",i,template=value)
        self.sock.sendall(self.report(i,req,1 if ok else 2))

    def session(self):
        self.nonce=self.sock.recv(32,socket.MSG_WAITALL)
        if len(self.nonce)!=32:
            raise ConnectionError()
        self.serial={}
        self.log("connected")
        if self.negative:
            i=next(iter(self.devices))
            valid=self.report(i)
            self.sock.sendall(self.report(999)+self.report(i,length=193)+self.report(i,length=2)+
                              valid[:-32]+bytes(32)+valid+valid)
        buf=b""
        due=0
        while not self.done.is_set():
            control=self.root/"scenario"
            if control.exists():
                action,device=control.read_text().split()
                control.unlink()
                self.change(action,int(device))
                due=0
            if time.monotonic()>=due:
                due=time.monotonic()+self.interval
                self.sock.sendall(b"".join(self.report(i) for i in self.devices if i not in self.disabled))
            if select.select([self.sock],[],[],.05)[0]:
                data=self.sock.recv(4096)
                if not data:
                    raise ConnectionError()
                buf+=data
                while len(buf)>=256:
                    self.execute(buf[:256])
                    buf=buf[256:]

    def run(self):
        try:
            while not self.done.is_set():
                try:
                    with socket.create_connection(("127.0.0.1",self.port),2) as self.sock:
                        self.session()
                except OSError:
                    self.done.wait(.4)
        except Exception as exc:
            self.error=exc
            self.log("error",reason=type(exc).__name__)

    def __enter__(self):
        self.start()
        return self

    def __exit__(self,*_):
        self.done.set()
        self.join(5)
        assert not self.is_alive()
        if self.error:
            raise self.error


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root",type=Path)
    parser.add_argument("--interval",type=float,default=1)
    args=parser.parse_args()
    if not .25<=args.interval<=1:
        parser.error("Interval must be 0.25 to 1 seconds")
    with Simulator(args.root,args.interval) as sim:
        while sim.is_alive():
            sim.join(.5)
