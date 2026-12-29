"""Check numeric evidence independently of the live serial and audit checks."""
import argparse
import json
from pathlib import Path
from statistics import median


def require(condition,message):
    if not condition:
        raise ValueError(message)


def summarize(rows,accel='kvm',lab=False):
    expected=['ready']+['login']*5+['auth','idle','fault','orbit','orbit','active']
    turn=['command','command','stock','delivery','sample']
    require(rows and rows[-1]['event']=='stress-end','No completed run')
    end=rows[-1]
    n=end['cycles']
    require(n>0 and len(rows)==len(expected)+n*len(turn)+2 and
            [r['event'] for r in rows]==expected+turn*n+['last','stress-end'],'Missing activity')
    require(all(a['t']<=b['t'] for a,b in zip(rows,rows[1:])), 'Time moved backwards')
    ready=rows[0]
    fixture=ready.get('fixture','deployment')
    require(fixture==('fresh-lab-3600' if lab else 'deployment'),'Wrong session policy fixture')
    require(ready['kvm'] is (accel=='kvm') and ready['display']=='wslg' and ready['profile']=='balanced',
            'Wrong environment')
    require(sorted(r['node'] for r in rows[1:6])==[2,3,4,5,6],'Missing user')
    require([r['node'] for r in rows[9:11]]==[2,3],'Missing moving view')
    first,last=rows[6],rows[-2]
    require(end['seconds']>=1800 and abs(last['t']-first['t']-end['seconds'])<1,'Incomplete half hour')
    previous=first['stats']['records']
    delivery=[]
    for i in range(n):
        offset=len(expected)+i*len(turn)
        door,light,stock,loss,sample=rows[offset:offset+len(turn)]
        require((door['node'],door['device'],light['node'],light['device'])==(4,11,5,117)
                and previous<door['sequence']<light['sequence'],'Wrong or repeated command')
        previous=light['sequence']
        require(stock['cycle']==i and 0<loss['seconds']<=sample['seconds'],'Missing stock or signal change')
        delivery.append(loss['seconds'])
    points=[r for r in rows if 'stats' in r]
    for r in points:
        s=r['stats']
        require(s['sessions']==s['online']==s['secure']==5 and not s['stale'],'Missing session')
        require(all(first['stats'][k]==s[k] for k in ('success','failures')),'Unexpected login')
        require(r['metrics']['online']==76 and not r['field']['rejected'],'Device failure')
        require(len(r['services'])==len(r['cpu'])==len(r['rss'])==6 and
                all(v['apps']==1 and not v['dropped'] for v in r['services']),'Guest or input loss')
    for a,b in zip(points,points[1:]):
        require(all(a['field'][k]<b['field'][k] for k in ('reports','frames')),'Stalled telemetry')
    def span(values):
        return [min(values),max(values)]
    return dict(accelerator=accel,fixture=fixture,seconds=round(end['seconds'],3),cycles=n,commands=2*n,
                delivery_median_s=median(delivery),delivery_max_s=max(delivery),
                qemu_rss_mib=span([sum(r['rss']) for r in points]),
                wsl_used_mib=span([r['used_mib'] for r in points]),
                wsl_cpu_pct=span([r['host_cpu'] for r in points if r['event']=='sample']),
                new_records=last['stats']['records']-first['stats']['records'],
                **{'new_'+k:last['field'][k]-first['field'][k] for k in ('reports','frames')})


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace',type=Path)
    parser.add_argument('--accel',choices=('kvm','tcg'),default='kvm')
    parser.add_argument('--lab',action='store_true',help='Require the separate lab fixture')
    args=parser.parse_args()
    rows=[json.loads(line) for line in args.trace.read_text().splitlines()]
    print(json.dumps(summarize(rows,args.accel,args.lab),indent=2))
