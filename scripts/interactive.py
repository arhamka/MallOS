"""Drive only the test deployment's QMP sockets, never the operator's desktop."""
import argparse
import contextlib
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import tempfile
import time

from desktop import desktop
from lifecycle import Deployment
from provision import issue,read_handout
from incident_test import fault_event
from scenario import send
from resource_test import sample


def counters():
    mem={k:int(v) for k,v in re.findall(r'^(\w+):\s+(\d+)',Path('/proc/meminfo').read_text(),re.M)}
    vm=dict(re.findall(r'^(pswp\w+) (\d+)',Path('/proc/vmstat').read_text(),re.M))
    cpu=list(map(int,Path('/proc/stat').read_text().splitlines()[0].split()[1:9]))
    return dict(used_mib=(mem['MemTotal']-mem['MemAvailable'])//1024,
                swap_mib=(mem['SwapTotal']-mem['SwapFree'])//1024,
                cpu=sum(cpu),idle=cpu[3]+cpu[4],swap_in=int(vm['pswpin']),swap_out=int(vm['pswpout']),
                **{k:int(Path('/proc/pressure',k).read_text().splitlines()[0].split('total=')[1])
                   for k in ('memory','io')})


def completed_orbit(text):
    """Serial writes can split the marker, digits or line terminator."""
    return re.search(r'Orbit end frames=(\d+) elapsed=\d+ render=\d+ max=\d+ performance=\d+\r?\n',text)


class Bench(Deployment):
    def __init__(self,root,args):
        super().__init__(root,args.stations)
        if args.lab:
            # Separate test issuance only. Never alter the stopped-profile
            # copy, a sealed DB, or any session that has already started.
            credentials=read_handout(self.media/'accounts.txt')
            self.media=root/'lab'
            self.media.mkdir(mode=0o700)
            issue(self.media,5,idle=300,lifetime=3600,credentials=credentials)
            self.disk=self.media/'1.raw'
            self.prefix=b''
            self.make=['make','-s','FIVE_DIR='+str(self.media)]
        self.args=args
        self.nodes=list(range(2,self.n+2))
        self.pipes={}
        self.out=Path("build/m71")/args.label
        self.out.mkdir(parents=True,exist_ok=True)
        self.start=time.monotonic()
        self.trace=(self.out/'data.jsonl').open('w')

    def record(self,kind,**fields):
        row=dict(event=kind,t=round(time.monotonic()-self.start,3),**fields)
        print(json.dumps(row),file=self.trace,flush=True)
        print(kind,row['t'],str(fields)[:220],flush=True)

    def attach(self,i):
        s=socket.socket(socket.AF_UNIX)
        s.settimeout(5)
        s.connect(str(self.root/f'{i}.qmp'))
        self.pipes[i]=s.makefile('rwb',buffering=0)
        s.close()
        assert 'QMP' in json.loads(self.pipes[i].readline())
        self.q(i,'qmp_capabilities')
        self.pids[i]=(self.root/f'{i}.pid').read_text()
        argv=Path(f'/proc/{self.pids[i]}/cmdline').read_bytes().decode().split('\0')
        assert argv[argv.index('-name')+1].endswith('-'+str(i))
        self.serial[i]=Path(argv[argv.index('-serial')+1].removeprefix('file:'))
        assert self.serial[i].is_relative_to(self.root)
        assert self.q(i,'query-status')['running']
        return self.q(i,'query-kvm')['enabled']

    def q(self,i,cmd,**params):
        f=self.pipes[i]
        f.write(json.dumps({'execute':cmd,'arguments':params}).encode()+b'\n')
        while True:
            r=json.loads(f.readline())
            if 'error' in r: raise RuntimeError(cmd,r['error'].get('class'))
            if 'return' in r: return r['return']

    def key(self,i,key):
        self.q(i,'send-key',keys=[dict(type='qcode',data=key)],**{'hold-time':20})

    def click(self,i,x,y):
        move=[dict(type='abs',data=dict(axis=a,value=v*32767//w))
              for a,v,w in (('x',x,1280),('y',y,720))]
        self.q(i,'input-send-event',events=move)
        time.sleep(.08)
        for down in (True,False):
            self.q(i,'input-send-event',events=[dict(type='btn',data=dict(button='left',down=down))])
            time.sleep(.08 if down else .27)

    def shot(self,i,name):
        path=(self.out/(name+'.png')).resolve()
        self.q(i,'screendump',filename=str(path),format='png')
        assert path.read_bytes().endswith(b'IEND\xaeB`\x82')

    def signin(self,nodes):
        accounts=(self.media/'accounts.txt').read_text().splitlines()
        inputs={}
        for i in nodes:
            name,pwd=accounts[i-2].split()
            if not re.fullmatch('[a-z0-9]+',name+pwd): raise ValueError('Requires alphanumeric test accounts')
            inputs[i]=['esc',*name,'tab',*pwd]
        for j in range(max(map(len,inputs.values()))):
            for i in nodes:
                if j<len(inputs[i]):self.key(i,inputs[i][j])
            time.sleep(.085)
        starts={i:len(self.log(i)) for i in nodes}
        t=time.monotonic()
        for i in nodes:self.key(i,'ret')
        waiting=set(nodes)
        while waiting:
            for i in list(waiting):
                log=self.log(i)[starts[i]:]
                assert 'Login rejected' not in log and 'MallShell offline' not in log,i
                if 'MallShell plan synced' in log:
                    assert f'authenticated role={i-1}' in log
                    self.record('login',node=i,seconds=round(time.monotonic()-t,3))
                    waiting.remove(i)
            self.pump()
            assert time.monotonic()-t<45,waiting

    def begin(self):
        self.clock=time.monotonic()
        self.base=counters()
        self.prev=self.usage()

    def usage(self):
        result={}
        for i,pid in self.pids.items():
            f=Path('/proc',str(pid),'stat').read_text().rsplit(')',1)[1].split()
            result[i]=((int(f[11])+int(f[12]))/os.sysconf('SC_CLK_TCK'),int(f[21])//256)
        return result

    def stats(self,phase):
        dt=time.monotonic()-self.clock
        now=self.usage()
        host=counters()
        delta={k:v-self.base[k] for k,v in host.items()}
        usage=[round(100*(v[0]-self.prev[i][0])/dt,2) for i,v in now.items()]
        core=self.log(1).rsplit('\n',1)[0]
        self.record(phase,seconds=round(dt,2),cpu=usage,rss=[v[1] for v in now.values()],
                    host_cpu=round(100*(1-delta['idle']/delta['cpu']),2),
                    used_mib=host['used_mib'],swap_mib=host['swap_mib'],
                    pressure={k:delta[k] for k in ('swap_in','swap_out','memory','io')},
                    metrics=sample(core,'Metrics proc='),field=sample(core,'Field reports='),
                    stats=sample(core,'Core stats secure='),services=[sample(self.log(i).rsplit('\n',1)[0],'SERVICES devices=') for i in self.pids])

    @contextlib.contextmanager
    def deployment(self):
        # Add one private QMP test port per VM. Keep all normal launch options.
        wrapper=self.root/'qemu-system-x86_64'
        real=shutil.which(wrapper.name)
        wrapper.write_text(f"""#!/usr/bin/python3
import os,sys
from pathlib import Path
exe={real!r}
args=sys.argv[1:]
if '-name' in args:
    node=int(args[args.index('-name')+1].split('-')[-1])
    path=Path(__file__).parent/str(node)
    path.with_suffix('.pid').write_text(str(os.getpid()))
    args+=['-qmp',f'unix:{{path}}.qmp,server=on,wait=off']
os.execv(exe,[exe,*args])
""")
        wrapper.chmod(0o700)
        env=dict(os.environ,PATH=str(self.root)+':'+os.environ['PATH'],TMPDIR=str(self.root),
                 PROFILE=self.args.profile,PYTHONUNBUFFERED='1')
        target='mall'+('-headless' if self.args.display=='none' else '')+self.suffix
        with self.output.open('w') as out:
            self.start=time.monotonic()
            self.proc=subprocess.Popen([*self.make,target],env=env,stdout=out,stderr=out)
            try:
                self.wait(lambda:f'Ready with {self.n+1} guests' in self.output.read_text(),115)
                enabled=[self.attach(i) for i in [1,*self.nodes]]
                assert len(set(enabled))==1
                self.record('ready',kvm=enabled[0],display=self.args.display,profile=self.args.profile,
                            fixture='fresh-lab-3600' if self.args.lab else 'deployment',host=counters())
                if self.args.display!='none':
                    from desktop import mouse
                    for i,pid in self.pids.items():
                        assert mouse('search','--onlyvisible','--pid',pid)
                yield
            finally:
                if self.proc.poll() is None:
                    subprocess.run([*self.make,'stop'+self.suffix],timeout=55,check=True)
                for f in self.pipes.values():f.close()
                self.trace.close()
                shutil.copyfile(self.output,self.out/'startup.log')
                for file in (Path('build')/os.getenv('ACCEL','auto')).glob('live-*.log'):
                    shutil.copyfile(file,self.out/file.name)
                self.check_exit()

    def exercise(self):
        with self.deployment():
            self.begin()
            if self.args.sequential:
                for i in self.nodes:self.signin([i])
            else:self.signin(self.nodes)
            self.marker(1,f'online={self.n} sessions={self.n} stale=0')
            self.window_start=time.monotonic()
            self.offsets={i:len(self.log(i)) for i in self.pids}
            self.stats('auth')
            self.begin()
            time.sleep(10)
            self.stats('idle')
            if self.args.display=='none': return
            self.shot(1,'active')
            self.begin()
            for i in (2,3):
                self.click(i,90,205)
                self.shot(i,'map'+str(i))
                self.marker(i,'Center page=1 ')
                self.click(i,510,108)
                self.marker(i,'Twin mode=1')
            self.click(4,90,260)
            self.marker(4,'Center page=2 ')
            offsets={i:len(self.log(i)) for i in self.pids}
            orbit_start={}
            for i in (2,3):
                orbit_start[i]=time.monotonic()
                self.click(i,673,106)
            start=time.monotonic()
            send(self.media,'loss',10)
            def event():return fault_event(self.prefix,self.log(1)[offsets[1]:],10,1)
            self.wait(event)
            for i in (2,3,4):self.marker(i,event(),offsets[i])
            self.record('fault',seconds=round(time.monotonic()-start,3))
            send(self.media,'restore',10)
            for i in (2,3):
                self.wait(lambda:completed_orbit(self.log(i)[offsets[i]:]))
                frames=int(completed_orbit(self.log(i)[offsets[i]:])[1])
                assert frames>0
                self.record('orbit',node=i,frames=frames,seconds=round(time.monotonic()-orbit_start[i],3))
            self.stats('active')
            if self.args.delay:
                self.delay()
            if self.args.stress or self.args.trial:
                self.stress(1800 if self.args.stress else 65)

    def nav(self,i,page):
        routes={2:[0,1,2,3,4,5,6,7,8,10,11],3:[0,1,2,3,4,5,6,7,8,10],
                4:[0,1,2,3,4,5,8,10],5:[0,1,3,4,5,6,7,8,10],6:[0,1,5,9,10]}
        slot=routes[i].index(page)
        start=len(self.log(i))
        self.click(i,90,150+55*slot if slot<=6 else 480+44*(slot-6))
        self.marker(i,f'Center page={page} ',start)

    def command(self,i,device,x,y):
        before=len(self.log(1))
        self.click(i,x,y)
        self.click(i,768,400)
        def confirmed():
            return re.search(rf'Gateway device={device} event=25 .*?outcome=2 seq=(\d+)',self.log(1)[before:])
        self.wait(confirmed,12)
        seq=confirmed()[1]
        self.marker(i,f'event={seq} source={device} action=25')
        self.record('command',node=i,device=device,sequence=int(seq))

    def exercise_roles(self,cycle):
        self.nav(4,3)
        self.command(4,11,1100,628)
        self.nav(4,2)
        self.nav(5,7)
        self.click(5,912 if cycle%2==0 else 1052,365)
        self.command(5,117,1100,327)
        self.nav(5,6)
        self.nav(6,9)
        start=len(self.log(6))
        self.click(6,1153,412)
        self.click(6,393,457)
        self.key(6,'1')
        time.sleep(.15)
        self.click(6,977,605)
        self.click(6,763,400)
        self.wait(lambda:re.search(r'source=\d+ action=35\b',self.log(6)[start:]),10)
        self.nav(6,10)
        self.click(6,347,167)
        if not cycle:
            for i in (4,5,6):self.shot(i,'role'+str(i))
        self.record('stock',cycle=cycle)

    def stable(self):
        logs={i:self.log(i)[self.offsets[i]:] for i in self.pids}
        assert not re.search(r'Core (offline|stale|recovered|online) node|journal_errors=[1-9]|sessions=[0-4] ',logs[1])
        for i,log in logs.items():
            assert not re.search(r'dropped=[1-9]|MallShell (expired|offline|revoked|stale|exited|authenticated|logged out)',log),i
            if 2<=i<=5:assert not re.search(r'source=\d+ action=35\b',log)
            if i>=5:assert 'source=10 action=' not in log
        core=self.log(1).rsplit('\n',1)[0]
        assert sample(core,'Metrics proc=')['online']==76
        field=sample(core,'Field reports=')
        assert not field['rejected'] and field['frames']>self.last_frames
        self.last_frames=field['frames']

    def stress(self,duration):
        self.last_frames=0
        deadline=self.window_start+duration
        period=15 if self.args.busy else 55
        cycle=0
        self.begin()
        while time.monotonic()<deadline-22:
            t=time.monotonic()
            starts={i:len(self.log(i)) for i in self.pids}
            for i in (2,3):
                self.click(i,673,106)
                self.marker(i,'Orbit begin',starts[i])
            self.exercise_roles(cycle)
            for i in (2,3):self.wait(lambda:completed_orbit(self.log(i)[starts[i]:]))
            start=time.monotonic()
            send(self.media,'loss',10)
            self.wait(lambda:re.search('device=10 event=(20|21) health=1 bits=1',self.log(1)[starts[1]:]),10)
            event=re.search(r'device=10 event=(20|21) health=1 bits=1 .*?seq=(\d+)',self.log(1)[starts[1]:])
            for i in (2,3,4):
                self.marker(i,f'state device=10 version={event[2]} health=1 bits=1',starts[i])
            self.record('delivery',seconds=round(time.monotonic()-start,3))
            send(self.media,'restore',10)
            self.marker(1,'device=10 event=20 health=1 bits=0',starts[1])
            self.stable()
            self.stats('sample')
            self.begin()
            cycle+=1
            time.sleep(max(0,min(t+period,deadline)-time.monotonic()))
        time.sleep(max(0,deadline-time.monotonic()))
        self.stable()
        elapsed=time.monotonic()-self.window_start
        assert cycle and elapsed>=duration and elapsed<duration+25
        if self.args.busy:assert cycle>=100
        self.stats('last')
        self.record('stress-end',seconds=elapsed,cycles=cycle,period=period)
        self.shot(1,'end')
        if self.args.trial:self.restart_one()

    def restart_one(self):
        node=6
        before=len(self.log(1))
        pid=self.pids[node]
        identity=(self.media/'6.node').read_bytes()
        self.q(node,'quit')
        self.pipes.pop(node).close()
        self.wait(lambda:not Path('/proc',pid).exists())
        self.marker(1,'Core offline node=6',before)
        for i in range(1,node):assert self.q(i,'query-status')['running']
        subprocess.run([*self.make,'restart-workstation-five','WS=6'],check=True,timeout=15)
        self.wait(lambda:(self.root/'6.pid').read_text()!=pid and (self.root/'6.qmp').is_socket())
        self.attach(6)
        self.marker(6,'MallShell secure')
        assert 'MallShell authenticated' not in self.log(6)
        self.signin([6])
        self.marker(1,'online=5 sessions=5 stale=0',before+ self.log(1)[before:].index('Core offline node=6'))
        assert identity==(self.media/'6.node').read_bytes()
        self.record('restart',node=6)

    def delay(self):
        offsets={i:len(self.log(i)) for i in self.pids}
        if self.args.guard:
            self.nav(4,3)
            self.click(4,1100,628)
            self.marker(4,'Center confirmation device=11 ',offsets[4])
        self.q(1,'stop')
        try:
            until=time.monotonic()+8.8
            if self.args.guard:
                time.sleep(6)
                assert 'MallShell stale' in self.log(4)[offsets[4]:]
                self.click(4,768,400)
                # Local browsing should still accept complete pointer gestures.
                page_start=len(self.log(4))
                self.click(4,90,260)
                self.wait(lambda:'Center page=2 ' in self.log(4)[page_start:],until-time.monotonic())
                assert time.monotonic()<until
                assert 'MallShell recovered' not in self.log(4)[offsets[4]:]
            time.sleep(max(0,until-time.monotonic()))
            self.shot(2,'delayed')
        finally:
            self.q(1,'cont')
        time.sleep(10)
        states=[self.log(i)[offsets[i]:] for i in self.nodes]
        drops=sum('MallShell offline' in s for s in states)
        self.record('delay',offline=drops,stale=sum('MallShell stale' in s for s in states))
        self.shot(2,'after')
        if self.args.baseline:assert drops
        else:
            assert not drops
            assert all('MallShell recovered' in s and 'MallShell reconnecting' in s and
                       'MallShell authenticated' not in s for s in states)
            assert f'sessions={self.n} stale=0' in self.log(1)[-4500:]
            if self.args.guard:
                assert 'device=11 event=24' not in self.log(1)[offsets[1]:]
                assert not any('Center page=0' in log for log in states)
                start={i:len(self.log(i)) for i in self.pids}
                send(self.media,'loss',10)
                def fault():
                    # The first loss already opened a case since the boot snapshot.
                    change=re.search(r'device=10 event=20 health=1 bits=1 .*?seq=(\d+)',
                                     self.log(1)[start[1]:])
                    return f'event={change[1]} source=10 action=20' if change else None
                self.wait(fault)
                for i in (2,3,4):
                    self.marker(i,fault(),start[i])
                for i in (5,6):
                    assert fault() not in self.log(i)[start[i]:]
                send(self.media,'restore',10)
                assert 'device=11 event=24' not in self.log(1)[offsets[1]:]
                self.record('guard',stale_replay=False,subscriptions=3)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('label')
    p.add_argument('--display',choices=['wslg','xvfb','none'],default='wslg')
    p.add_argument('--profile',choices=['quality','balanced','performance'],default='balanced')
    p.add_argument('--stations',type=int,choices=(3,5),default=5)
    p.add_argument('--busy',action='store_true',help='Drive a full stress cycle every 15 seconds')
    p.add_argument('--lab',action='store_true',help='Separate fresh one-hour-policy test group')
    for opt in ('sequential','delay','baseline','trial','stress','guard'):p.add_argument('--'+opt,action='store_true')
    args=p.parse_args()
    if args.busy:assert args.stress
    if args.lab:assert args.stress and args.stations==5
    if args.guard:assert args.delay and not args.baseline
    if args.stress or args.trial:
        assert args.stations==5 and not args.delay and args.display!='none'
    assert __debug__ and re.fullmatch('[a-zA-Z0-9-]+',args.label)
    with tempfile.TemporaryDirectory() as tmp:
        root=Path(tmp)
        with desktop(root) if args.display=='xvfb' else contextlib.nullcontext():
            Bench(root,args).exercise()
