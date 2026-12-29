"""Verify workstation themes across real reboots without touching issued disks."""
from pathlib import Path
import tempfile

from desktop import desktop
from gui import LAN, color, keys, pause, region, shot
from m6_gui import Screen
from mall import facilities
from mall_sync import login
from provision import issue
from qemu import GTK
from segment import prepare
from simulator import Simulator


def contrast():
    def luminance(rgb):
        def linear(channel):
            x = channel / 255
            return x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4
        return sum(linear(c)*k for c, k in zip(bytes.fromhex(rgb), (.2126, .7152, .0722)))
    for foreground in ('f5f5f7','b4b4bb','d6d6df','ffb340','ff756c','30d158'):
        for background in ('141416','1e1e20','28282b'):
            assert (luminance(foreground)+.05)/(luminance(background)+.05) >= 4.5
    assert (luminance('60afff')+.05)/(luminance('141416')+.05) >= 4.5


def run(root):
    issue(root, 3)
    prepare(root, rows=facilities())
    account = (root/'accounts.txt').read_text().splitlines()[0]
    # Leave the server up while the same workstation disk is rebooted.
    with desktop(root), LAN(root, 190, 'appearance-') as lan:
        core = lan.add('server.img')
        lan.until('Core listening')
        with Simulator(root, .25):
            lan.until('device=139 event=20 health=1', [core])
            lan.display = GTK
            frames = []
            for i, (theme, focus) in enumerate((('graphite','60afff'), ('midnight','14b8a6'), ('restored','60afff'))):
                node = lan.add('workstation.img', 2)
                lan.until('MallShell secure', [node])
                color(shot(lan, node, 'theme-login-'+theme), 675, 270, focus)
                if i:
                    assert 'Display preferences='+str(64 if i==1 else 0)+'\n' in node.log()
                login(lan, node, account)
                ui = Screen(lan, node)
                ui.nav(1)
                ui.click(510,108)
                lan.until('Twin geometry floors=4', [node])
                frames.append(region(ui.capture('theme-'+theme), 226, 199, 726, 410))
                if i==2:
                    break
                ui.click(880,32)
                ui.click(1110,176)
                ui.click(1000,508)
                assert 'Display save=1 flags='+str(64 if i==0 else 0)+'\n' in node.log()
                keys(lan,node,'esc')
                pause(lan,.4)
                assert region(ui.capture('switched-'+theme),226,199,726,410)!=frames[-1]
                ui.click(1180,32)
                lan.until('MallShell logged out',[node])
                lan.selector.unregister(node.sock)
                lan.nodes.remove(node)
                node.stop()
                pause(lan,1)
            assert frames[0]!=frames[1] and frames[0]==frames[2]
            assert 'PANIC' not in core.log()
    print('PASS Graphite contrast, Midnight live material change, login and 3D preferences across two reboots')


if __name__=='__main__':
    contrast()
    with tempfile.TemporaryDirectory() as temp:
        run(Path(temp))
