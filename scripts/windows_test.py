"""Run the actual Windows GUI against isolated copies, never the existing deployment."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import time
from accounttest import snapshot
from database import inspect
from launcher import state,running

COMPILER=Path('/mnt/c/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe')


def win(path):
    return subprocess.check_output(['wslpath','-w',str(path.resolve())],text=True).strip()


def run(mode):
    root=Path.cwd()
    evidence=root/'build/m72/windows'
    evidence.mkdir(parents=True,exist_ok=True)
    temp=subprocess.check_output(['/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe',
        '-NoProfile','-NonInteractive','-Command','[IO.Path]::GetTempPath()'],text=True,timeout=20).strip()
    host=subprocess.check_output(['wslpath','-u',temp],text=True).strip()
    with tempfile.TemporaryDirectory(prefix='m72-test-',dir=root/'build') as tmp, \
            tempfile.TemporaryDirectory(prefix='m72-test-',dir=host) as native:
        base=Path(tmp)
        work=base/'build'
        work.mkdir()
        gui=Path(native)
        shutil.copy('build/windows/MallOS.exe',gui)
        shutil.copytree('scripts',base/'scripts',ignore=shutil.ignore_patterns('__pycache__'))
        subprocess.run([COMPILER,'/nologo','/platform:x64','/warnaserror+','/reference:System.Drawing.dll',
                        '/out:'+win(gui/'Smoke.exe'),win(Path('windows/Smoke.cs'))],check=True,timeout=45)
        (gui/"Smoke.exe").chmod(0o700)
        def config(path):
            distro=subprocess.check_output(['wslpath','-w',str(base)],text=True).split('\\')[3]
            (gui/'MallOS.ini').write_text(f'Distro={distro}\nProject={path}\n')
        target=base/'absent' if mode=='missing' else base
        config('~/'+str(target.relative_to(Path.home())) if mode in ('run','idle') else target)
        if mode=='dependency':(base/'scripts/scenario.py').rename(base/'scripts/scenario.absent')
        profiles=[base/'private',base/'private-five']
        if mode=='run':
            for name in ('launcher-images.sha256','server.img','workstation.img'):
                shutil.copyfile(root/'build'/name,work/name)
            for profile in profiles:snapshot(root/profile.name,profile)
            prefixes=[inspect(p/'1.raw') for p in profiles]
        try:
            proc=subprocess.Popen([gui/'Smoke.exe',mode])
            start=time.monotonic()
            seen=set()
            duplicates=set()
            changes=[]
            while proc.poll() is None:
                if time.monotonic()-start>490:
                    raise TimeoutError('Windows test exceeded deadline')
                if mode=='run':
                    for i,profile in enumerate(profiles):
                        status=state(profile)
                        if status['state']!='Running':continue
                        ids=status['pids']
                        if len(ids)!=4+2*i:continue
                        assert status['accelerator']=='kvm'
                        if i not in seen:
                            seen.add(i)
                            duplicate=subprocess.run(['python3','scripts/launcher.py','start',str(3+2*i)],
                                                     cwd=base,capture_output=True,timeout=12)
                            assert duplicate.returncode and 'already running' in json.loads(duplicate.stdout)['error']
                            duplicates.add(i)
                        if i and (not changes or ids!=changes[-1]):changes.append(ids)
                time.sleep(.4)
            assert proc.returncode==0
            if mode=='run':
                assert duplicates=={0,1} and len(changes)==2,changes
                assert {k for k in changes[0] if changes[0][k]!=changes[1][k]}=={'2'}
                for i,p in enumerate(profiles):
                    assert not running(p)
                    assert inspect(p/'1.raw').startswith(prefixes[i])
                    assert not any((p/file).exists() for file in ('.field','.stop','.stations'))
                    assert 'Ready with' in (work/'launcher'/(p.name+'.log')).read_text()
                assert not any(Path('/proc',str(pid)).exists() for ids in changes for pid in ids.values())
                print('PASS only WS2 changed, preserved audit prefixes, rejected duplicates and released locks')
        finally:
            for p in profiles:
                if running(p):
                    subprocess.run(['python3','scripts/network.py','--directory',str(p),'--stop'],
                                   cwd=base,timeout=55,check=True)
            for path in gui.glob('*.png'):shutil.copyfile(path,evidence/path.name)
            for path in (work/'launcher').glob('*.log'):shutil.copyfile(path,evidence/path.name)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('mode',choices=('idle','missing','dependency','run'))
    assert __debug__
    run(parser.parse_args().mode)
