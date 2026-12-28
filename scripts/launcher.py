"""Local Windows launcher bridge. Only fixed profiles in this WSL installation."""
import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time

from mallfs import size
from network import lock, private_file
from qemu import OVMF, PROFILES, accelerator

IMAGES=[Path('build',name+'.img') for name in ('server','workstation')]
MANIFEST=Path('build/launcher-images.sha256')
LOGS=Path('build/launcher')


def digests():
    lines=[]
    for image in IMAGES:
        if image.is_symlink() or not image.is_file():
            raise ValueError(f'Missing {image}. Install the images or use Rebuild.')
        with image.open('rb') as f:
            lines.append(hashlib.file_digest(f,'sha256').hexdigest()+'  '+str(image))
    return '\n'.join(lines)+'\n'


def validate(media,count):
    if not shutil.which('qemu-system-x86_64'):
        raise ValueError('Missing qemu-system-x86_64. Install qemu-system-x86 and qemu-system-gui.')
    for name in ('OVMF_CODE_4M.fd','OVMF_VARS_4M.fd'):
        if not (OVMF/name).is_file():raise ValueError('Missing '+name+'. Install ovmf.')
    displays=subprocess.run(['qemu-system-x86_64','-display','help'],capture_output=True,text=True,timeout=10,check=True)
    if 'gtk' not in displays.stdout+displays.stderr:raise ValueError('Install qemu-system-gui for GTK.')
    if not Path('/tmp/.X11-unix/X0').is_socket():
        raise ValueError('WSLg X11 is unavailable. Check WSLg before launching.')
    for file in ('network','scenario','simulator','lan','segment','mall','qemu','mallfs','interaction'):
        if not Path('scripts',file+'.py').is_file():raise ValueError('Missing deployment script '+file)
    if not MANIFEST.is_file() or MANIFEST.read_text()!=digests():
        raise ValueError('Missing or mismatched image checksums. Verify the release or use Rebuild.')
    if not media.exists():raise ValueError(f'Missing {media}. Follow the first installation instructions.')
    if os.path.lexists(media/'.pending-accounts'):raise ValueError('Finish pending account maintenance first.')
    for file in ['accounts.bin']+[str(i)+'.node' for i in range(1,count+2)]:
        private_file(media/file)
    # An existing set with a missing volume needs recovery, never implicit recreation.
    disks=[media/f'{i}.raw' for i in range(1,count+2)]
    if any(os.path.lexists(p) for p in disks):
        for p in disks:
            private_file(p)
            if p.stat().st_size!=size():raise ValueError('Invalid MallFS volume '+p.name)


def running(media):
    if not os.path.lexists(media):return False
    if media.is_symlink() or not media.is_dir() or media.stat().st_uid!=os.getuid() or media.stat().st_mode&0o077:
        raise ValueError('Unsafe profile directory '+str(media))
    fd=os.open(media,os.O_DIRECTORY|os.O_NOFOLLOW|os.O_RDONLY)
    try:return not lock(fd)
    finally:os.close(fd)


def request(media,data):
    with tempfile.TemporaryDirectory() as root,socket.socket(socket.AF_UNIX,socket.SOCK_DGRAM) as sock:
        sock.bind(str(Path(root)/'reply'))
        sock.settimeout(3)
        sock.connect(str(media/'.stations'))
        sock.send(data)
        return sock.recv(1024).decode()


def state(media):
    if not running(media):return dict(state='Stopped',pids={})
    try:
        status=json.loads(request(media,b'status'))
        return dict(state='Running' if status.pop('ready') else 'Starting',**status)
    except (OSError,ValueError):
        return dict(state='Busy',pids={})


def start(args,media,log):
    if running(media):raise ValueError('This deployment is already running.')
    validate(media,args.count)
    env=dict(os.environ,PROFILE=args.profile,DISPLAY=':0',GDK_BACKEND='x11',PYTHONUNBUFFERED='1')
    cmd=[sys.executable,'scripts/network.py','--mall','--directory',str(media),'--workstations',str(args.count)]
    with log.open('ab') as output:
        output.write(time.strftime('\n%Y-%m-%d %H:%M:%S  Launch\n').encode())
        output.flush()
        child=subprocess.Popen(cmd,stdin=subprocess.DEVNULL,stdout=output,stderr=output,
                               start_new_session=True,env=env)
    deadline=time.monotonic()+15
    while time.monotonic()<deadline:
        if child.poll() is not None:raise RuntimeError('Launch failed. See '+str(log))
        if running(media):return
        time.sleep(.1)
    raise TimeoutError('Waiting for launch lock. Check diagnostics.')


def restart(args,media):
    if not 2<=args.station<=args.count+1:raise ValueError('Invalid workstation')
    current=state(media)
    if current['state']!='Running':raise ValueError('Start the deployment first.')
    if str(args.station) in current['pids']:
        if request(media,f'close {args.station}'.encode())!='Closing workstation':
            raise RuntimeError('Could not close the selected workstation.')
        deadline=time.monotonic()+15
        while str(args.station) in state(media)['pids']:
            if time.monotonic()>=deadline:raise TimeoutError('Workstation is still closing.')
            time.sleep(.2)
    result=request(media,str(args.station).encode())
    if not result.startswith('Started '):raise RuntimeError(result)


def perform(args):
    media=Path('private-five' if args.count==5 else 'private')
    log=LOGS/(media.name+'.log')
    if args.action=='stop':
        if running(media):
            subprocess.run([sys.executable,'scripts/network.py','--directory',str(media),'--stop'],
                           capture_output=True,timeout=55,check=True)
    elif args.action=='restart':restart(args,media)
    elif args.action=='start':start(args,media,log)
    elif args.action in ('rebuild','manifest'):
        if any(running(Path(f)) for f in ('private','private-five')):
            raise RuntimeError('Stop both deployments before rebuilding.')
        if args.action=='rebuild':
            with (LOGS/'build.log').open('ab') as out:
                subprocess.run(['make','-sj4','all'],stdout=out,stderr=out,check=True,timeout=600)
        MANIFEST.write_text(digests())
    info=state(media)
    available=next(int(row.split()[1])//1024 for row in Path('/proc/meminfo').read_text().splitlines()
                   if row.startswith('MemAvailable:'))
    info.update(cpu=len(os.sched_getaffinity(0)),available=available,mode=accelerator(),
                stations=','.join(sorted(info['pids'])),log=str(log),message='')
    if args.action=='diagnostics':validate(media,args.count)
    if log.is_file():
        with log.open('rb') as f:
            f.seek(max(0,log.stat().st_size-4096))
            lines=f.read().decode(errors='replace').splitlines()
        info['message']='\n'.join(lines[-10:])
    return info


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('action',choices=['status','diagnostics','start','stop','restart','rebuild','manifest'])
    parser.add_argument('count',type=int,choices=[3,5],nargs='?',default=5)
    parser.add_argument('profile',choices=PROFILES,nargs='?',default='balanced')
    parser.add_argument('station',type=int,nargs='?',default=2)
    args=parser.parse_args()
    if Path.cwd()!=Path(__file__).resolve().parent.parent:
        raise RuntimeError('Start the launcher from the configured project directory.')
    os.umask(0o077)
    LOGS.mkdir(mode=0o700,parents=True,exist_ok=True)
    if LOGS.is_symlink() or LOGS.stat().st_uid!=os.getuid() or LOGS.stat().st_mode&0o077:
        raise ValueError('Use a private build/launcher log directory')
    with (LOGS/'control.lock').open('a') as f:
        if args.action not in ('status','diagnostics'):
            fcntl.flock(f,fcntl.LOCK_EX|fcntl.LOCK_NB)
        print(json.dumps(perform(args)))


if __name__=='__main__':
    try:main()
    except (OSError,ValueError,RuntimeError,subprocess.SubprocessError) as error:
        print(json.dumps(dict(error=str(error))))
        sys.exit(1)
