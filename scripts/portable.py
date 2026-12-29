"""Stage a local Windows hand-in beside the preserved M7 release."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import time
from zipfile import ZipFile, ZIP_DEFLATED

from office_privacy import verify as verify_office
from release import digest,git,notices,public,release,source

PAYLOAD=set("""MallOS-source.tar.gz REVISION server.img workstation.img MallOS.exe MallOS.ini
MallOS-report.docx MallOS-presentation.pptx MallOS.mp4 recording.json
RELEASE.md WINDOWS.md M7_REPORT.md M71_PERFORMANCE.md M72_REPORT.md THIRD-PARTY-NOTICES.txt DEMO.md VIVA.md
Launcher-idle.png Launcher-standard.png Launcher-complete.png""".split())


def tested_controller():
    expected=('windows/MallOS.cs','windows/MallOS.ini','build/windows/MallOS.exe','build/windows/MallOS.ini')
    saved=Path('build/windows/tested.sha256').read_text()
    if saved!=''.join(f'{digest(Path(name))}  {name}\n' for name in expected):
        raise ValueError('Verify the exact Windows build before packaging')
    if Path(expected[1]).read_bytes()!=Path(expected[3]).read_bytes():
        raise ValueError('Use the public ini template for the portable build')


def boot_extracted(src):
    """Exercise only newly generated accounts and volumes in the temporary extraction."""
    env=dict(os.environ,ACCEL='auto')
    def launch(action,count):
        out=subprocess.run(['python3','scripts/launcher.py',action,str(count)],cwd=src,
                           capture_output=True,text=True,timeout=65,env=env,check=True)
        return json.loads(out.stdout)
    for count,name in ((3,'private'),(5,'private-five')):
        subprocess.run(['python3','scripts/provision.py',name,'--workstations',str(count)],
                       cwd=src,check=True,timeout=60,env=env,stdout=subprocess.DEVNULL)
        if launch('diagnostics',count)['state']!='Stopped':
            raise RuntimeError('Unexpected state before first boot')
        try:
            info=launch('start',count)
            deadline=time.monotonic()+120
            while info['state']!='Running':
                if info['state']=='Stopped' or time.monotonic()>=deadline:
                    raise RuntimeError('Fresh group failed to start')
                time.sleep(1)
                info=launch('status',count)
            ids=info['pids']
            if sorted(map(int,ids))!=list(range(1,count+2)):
                raise RuntimeError('Incomplete group')
        finally:
            stopped=launch('stop',count)
        if stopped['state']!='Stopped' or any(Path('/proc',str(pid)).exists() for pid in ids.values()):
            raise RuntimeError('Fresh group failed to stop')
        print('PASS verified prebuilt images, fresh group, secure stations and shutdown',count+1,info['accelerator'])


def verify(archive,boot=False):
    checksum=archive.with_suffix('.zip.sha256')
    if checksum.read_text()!=f'{digest(archive)}  {archive.name}\n':
        raise ValueError('Archive checksum mismatch')
    with tempfile.TemporaryDirectory(dir='build') as tmp,ZipFile(archive) as z:
        names=z.namelist()
        if len(set(names))!=len(names) or set(names)!=PAYLOAD|{'SHA256SUMS'}:
            raise ValueError('Unexpected ZIP member')
        if archive.stat().st_size>=2**31:
            raise ValueError('Release asset must be smaller than 2 GiB')
        if z.testzip():raise ValueError('ZIP CRC failed')
        z.extractall(tmp)
        folder=Path(tmp)
        lines=(folder/'SHA256SUMS').read_text().splitlines()
        if lines!=[f'{digest(folder/name)}  {name}' for name in sorted(PAYLOAD)]:
            raise ValueError('Manifest coverage mismatch')
        subprocess.run(['sha256sum','-c','SHA256SUMS'],cwd=tmp,check=True)
        commit=(folder/'REVISION').read_text().strip()
        if commit!=git('rev-parse','HEAD').decode().strip():raise ValueError('Unexpected revision')
        for name in ('server.img','workstation.img','MallOS.exe','MallOS.ini'):
            path=Path('build/windows' if name.startswith('MallOS.') else 'build',name)
            if digest(path)!=digest(folder/name):raise ValueError('Changed binary '+name)
        if (folder/'MallOS.exe').read_bytes()[:2]!=b'MZ':raise ValueError('Invalid executable')
        # A sidecar can be replaced along with its ZIP. Authenticate the entire
        # source against the local Git revision before running an extracted Makefile.
        with tempfile.TemporaryDirectory(dir='build') as check:
            reference=Path(check)/'reference.tar.gz'
            notices(Path(check,'THIRD-PARTY-NOTICES.txt'))
            if digest(folder/'THIRD-PARTY-NOTICES.txt')!=digest(Path(check,'THIRD-PARTY-NOTICES.txt')):
                raise ValueError('Missing or altered copyright notice')
            source(commit,reference)
            if digest(reference)!=digest(folder/'MallOS-source.tar.gz'):
                raise ValueError('Source differs from local Git revision')
        with tarfile.open(folder/'MallOS-source.tar.gz') as tar:
            for item in tar:
                path=Path(item.name)
                if path.parts[0]!='MallOS' or '..' in path.parts:raise ValueError('Unsafe archive')
                if item.isdir():continue
                if not item.isfile() or not public(path.relative_to('MallOS')):
                    raise ValueError('Unexpected source entry')
            tar.extractall(folder,filter='data')
        src=folder/'MallOS'
        for path in ('scripts/network.py','scripts/simulator.py','scripts/launcher.py','windows/MallOS.cs',
                     '.vscode/launch.json','.vscode/tasks.json','.github/workflows/boot.yml'):
            if digest(src/path)!=digest(Path(path)):raise ValueError('Missing or altered '+path)
        for name in ('DEMO.md','VIVA.md','RELEASE.md','M7_REPORT.md','M71_PERFORMANCE.md',
                     'M72_REPORT.md','WINDOWS.md'):
            if digest(folder/name)!=digest(src/'docs'/name):
                raise ValueError('Changed guide '+name)
        for name in ('idle','standard','complete'):
            if digest(folder/('Launcher-'+name+'.png'))!=digest(src/'docs/evidence/m72'/(name+'.png')):
                raise ValueError('Changed screenshot '+name)
        for path in ('academic/MallOS-report.docx','academic/MallOS-presentation.pptx',
                     'recording/MallOS.mp4','recording/recording.json'):
            if digest(folder/Path(path).name)!=digest(Path('build',path)):
                raise ValueError('Changed presentation material '+path)
        for path in ("MallOS-report.docx", "MallOS-presentation.pptx"):
            verify_office(folder/path)
        if boot:
            # Use a separate installation. No build products can leak into the clean rebuild.
            install=folder/'install'
            shutil.copytree(src,install)
            (install/'build').mkdir()
            for name in ('server.img','workstation.img'):
                shutil.copyfile(folder/name,install/'build'/name)
            subprocess.run(['python3','scripts/launcher.py','manifest'],cwd=install,check=True,timeout=30)
            boot_extracted(install)
        subprocess.run(['make','-sj4','all'],cwd=src,check=True,timeout=300)
        for name in ('server.img','workstation.img'):
            if digest(src/'build'/name)!=digest(folder/name):raise ValueError('Clean build mismatch')
        subprocess.run(['python3','scripts/launcher.py','manifest'],cwd=src,check=True)
        print('PASS independent extraction, exact manifest, clean rebuild and launch image manifest',commit)


def package():
    commit=git('rev-parse','HEAD').decode().strip()
    directory=Path('build',f'MallOS-M7.2-RC-{commit[:7]}')
    archive=Path(str(directory)+'.zip')
    if archive.exists() or directory.exists():raise FileExistsError(directory)
    if git('status','--porcelain'):raise RuntimeError('Resolve working tree before packaging')
    # The tested compiler output is retained. This compiler does not emit
    # deterministic PE metadata. Require exact source and executable hashes.
    tested_controller()
    release(True,directory)
    for name in ('MallOS.exe','MallOS.ini'):
        shutil.copyfile(Path('build/windows',name),directory/name)
    for name in ('WINDOWS.md','M71_PERFORMANCE.md','M72_REPORT.md'):
        shutil.copyfile(Path('docs',name),directory/name)
    for name in ('idle','standard','complete'):
        shutil.copyfile(Path('docs/evidence/m72',name+'.png'),directory/('Launcher-'+name+'.png'))
    files=sorted(p for p in directory.iterdir() if p.name!='SHA256SUMS')
    (directory/'SHA256SUMS').write_text(''.join(f'{digest(f)}  {f.name}\n' for f in files))
    with ZipFile(archive,'x',compression=ZIP_DEFLATED,compresslevel=6) as z:
        for f in sorted(directory.iterdir()):z.write(f,f.name)
    archive.with_suffix('.zip.sha256').write_text(f'{digest(archive)}  {archive.name}\n')
    return archive


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--check',type=Path)
    parser.add_argument('--boot',action='store_true',help='Boot both prebuilt groups on a local WSLg desktop')
    args=parser.parse_args()
    result=args.check or package()
    verify(result,args.boot)
    print(digest(result),result)
