"""Check host validation and VS Code commands without opening issued writable data."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
from unittest.mock import patch
import qemu


def run():
    tasks=json.loads(Path('.vscode/tasks.json').read_text())['tasks']
    configs=json.loads(Path('.vscode/launch.json').read_text())['configurations']
    names={t['label'] for t in tasks}
    assert len(names)==len(tasks) and len(configs)==3
    for task in tasks:
        if task['command']=='make':
            # Print the recipe with make's dry run. Do not recurse through the regression tree.
            if 'regression' not in task['args']:
                subprocess.run(['make','-n',*task['args']],stdout=subprocess.DEVNULL,check=True,timeout=15)
        else:
            assert task['command']=='python3' and task['args'][0]=='scripts/launcher.py'
    for config in configs:
        assert config['preLaunchTask'] in names
        assert config['env']['PROFILE'] in qemu.PROFILES
        assert config['program']=='${workspaceFolder}/scripts/network.py'
        args=config['args']
        n=args[args.index('--workstations')+1]
        assert args[args.index('--directory')+1]=={'3':'private','5':'private-five'}[n]
    with tempfile.TemporaryDirectory() as folder:
        root=Path(folder)
        with patch.dict(os.environ,ACCEL='auto'),patch.object(qemu,'kvm_available',return_value=False):
            cmd=qemu.command(Path('server.img'),root/'vars')
            assert cmd[cmd.index('-accel')+1]=='tcg' and 'host' not in cmd
        for name in ('../private','invalid','quality;false'):
            with patch.dict(os.environ,ACCEL='tcg',PROFILE=name):
                try:qemu.command(Path('workstation.img'),root/'vars')
                except ValueError:continue
                raise AssertionError('Invalid profile accepted')
        with patch.dict(os.environ,ACCEL='tcg',PROFILE='balanced'):
            for file,ram in (('workstation.img','160M'),('server.img','192M')):
                cmd=qemu.command(Path(file),root/'vars')
                assert cmd[cmd.index('-m')+1]==ram and '-smp' not in cmd
        with patch.dict(os.environ,ACCEL='kvm'),patch.object(qemu,'kvm_available',return_value=True):
            cmd=qemu.command(Path('workstation.img'),root/'vars')
            assert cmd[cmd.index('-m')+1]=='128M' and '-smp' not in cmd
    print('PASS VS Code tasks, launch targets, profile validation, RAM and software fallback selection')


if __name__=='__main__':
    assert __debug__
    run()
