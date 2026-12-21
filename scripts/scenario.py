"""Local controls for the fictional simulator. No Core or workstation API."""
import argparse
import os
from pathlib import Path
import socket
import tempfile

from mall import CAMERA, DOOR, METER, LIGHT, SPEAKER, facilities
from segment import prepare
from simulator import Simulator

ACTIONS={"loss":10,"restore":10,"forced":11,"held":11,"normal":11,
         "offline":11,"online":11,"fail":11,"timeout":11,"start":0,"stop":0,
         "peak":116,"warning":116}


def parse(action,device):
    if action not in ACTIONS:
        raise ValueError("Unknown action")
    if action in ("start","stop"):
        return action,0
    if action=="restore":
        action="normal"
    kind=next((row[1] for row in facilities() if row[0]==device),None)
    extra={CAMERA:("loss",),DOOR:("forced","held","fail","timeout"),
           METER:("warning","peak"),LIGHT:("fail","timeout"),SPEAKER:("fail","timeout")}
    if kind not in extra or action not in ("offline","online","normal",*extra[kind]):
        raise ValueError("Control unavailable for this anchor")
    return action,device


class Group:
    def __init__(self,lan,interval):
        self.root=lan.root
        self.interval=interval
        self.sim=None
        self.started=False
        prepare(self.root,rows=facilities())
        self.control=socket.socket(socket.AF_UNIX,socket.SOCK_DGRAM)
        lan.cleanup.callback(self.control.close)
        path=lan.media/".field"
        if path.is_socket():
            path.unlink()  # launcher already owns the exclusive profile lock
        self.control.bind(str(path))
        self.control.setblocking(False)
        lan.cleanup.callback(path.unlink,missing_ok=True)
        lan.cleanup.callback(self.stop)

    def stop(self):
        if self.sim is not None:
            self.sim.__exit__(None,None,None)
            self.sim=None

    def start(self):
        self.started=True
        if self.sim is None:
            self.sim=Simulator(self.root,self.interval).__enter__()

    def tick(self,core):
        if not self.started and "Core listening" in core.log():
            self.start()
        if self.sim and self.sim.error:
            raise self.sim.error
        try:
            data,peer=self.control.recvfrom(100)
        except BlockingIOError:
            return
        try:
            name,device=data.decode("ascii").split()
            action,i=parse(name,int(device))
            if action=="start":
                self.start()
            elif action=="stop":
                self.stop()
            elif not self.sim:
                raise ValueError("Start simulators first")
            else:
                self.sim.change(action,i)
            message=f"Simulation {action} {i}".encode()
        except ValueError as exc:
            message=f"Error {exc}".encode()
        if peer:
            try:
                self.control.sendto(message,peer)
            except OSError:
                pass


def send(media,action,device):
    parse(action,device)
    path=media/".field"
    if media.is_symlink() or media.stat().st_uid!=os.getuid() or media.stat().st_mode&0o077 or not path.is_socket():
        raise SystemExit("Expected a running isolated mall profile")
    with tempfile.TemporaryDirectory() as tmp,socket.socket(socket.AF_UNIX,socket.SOCK_DGRAM) as s:
        s.bind(str(Path(tmp)/"reply"))
        s.settimeout(8)
        s.connect(str(path))
        s.send(f"{action} {device}".encode())
        reply=s.recv(200).decode()
        if reply.startswith("Error"):
            raise SystemExit(reply)
        print(reply,flush=True)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory",type=Path)
    parser.add_argument("action",choices=ACTIONS)
    parser.add_argument("device",nargs="?",type=int)
    args=parser.parse_args()
    send(args.directory,args.action,args.device if args.device is not None else ACTIONS[args.action])
