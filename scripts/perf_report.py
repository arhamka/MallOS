"""Summarize comparable WSLg samples. Publish only numeric aggregates."""
import argparse
import json
from pathlib import Path
import re
from statistics import mean, median


def rows(text,tag):
    return [{k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
            for line in text.splitlines() if tag in line]


def metrics(folder):
    entries=[json.loads(line) for line in (folder/'data.jsonl').read_text().splitlines()]
    by={row['event']:row for row in entries}
    ready=by['ready']
    idle=by['idle']
    auth=[row['seconds'] for row in entries if row['event']=='login']
    assert len(auth)==len(idle['cpu'])-1
    result={'VM count':len(idle['cpu']),'Startup s':ready['t'],
            'Login median s':median(auth),'Last login s':max(auth)}
    for name in ('idle','active'):
        if name not in by: continue
        row=by[name]
        services=row['services']
        result.update({name+' Core CPU %':row['cpu'][0],name+' mean WS CPU %':mean(row['cpu'][1:]),
                       name+' host CPU %':row['host_cpu'],name+' host used MiB':row['used_mib'],
                       name+' QEMU summed RSS MiB':sum(row['rss']),
                       name+' swap MiB':row['swap_mib'],name+' I/O wait µs':row['pressure']['io'],
                       name+' Core free MiB':services[0]['free']/256,
                       name+' WS2 free MiB':services[1]['free']/256,
                       name+' Core user MiB':services[0]['user_bytes']/1048576,
                       name+' WS2 user MiB':services[1]['user_bytes']/1048576,
                       name+' all heaps KiB':sum(v['heap'] for v in services)/1024 if all('heap' in v for v in services) else None,
                       name+' dropped input':sum(v['dropped'] for v in services),
                       name+' devices':row['metrics']['online']})
    server=(folder/'live-server-1.log').read_text(errors='replace')
    result['Argon2 median guest ms']=median(r['ticks']*2 for r in rows(server,'Argon2 KiB='))
    result['Core queue peak bytes']=max(r['queued'] for r in rows(server,'Metrics proc='))
    result['Event lag peak records']=max(r['lag'] for r in rows(server,'Metrics proc='))
    result['Journal peak logged Mcycles']=max((r['kcycles']/1000 for r in rows(server,'Journal action=')),default=0)
    intervals=[]
    beats=[]
    paints=[]
    fps=[]
    drops=peak=0
    for i in range(2,len(idle['cpu'])+1):
        log=(folder/f'live-workstation-{i}.log').read_text(errors='replace')
        live=log.split('MallShell plan synced',1)[1].split('MallShell stale')[0]
        drops+=live.count('MallShell offline')
        for r in rows(live,'Link interval='):
            beats.append(r['rtt']*2)
            if r['interval']:intervals.append(r['interval']*2)
        peak=max(peak,*(r['input_peak'] for r in rows(live,'SERVICES devices=')))
        if i in (2,3) and 'active' in by:
            scene=live.split('Orbit begin',1)[1]
            end=rows(scene,'Orbit end')[0]
            fps.append(500*end['frames']/end['elapsed'])
            paints.extend(rows(scene.split('Orbit end')[0],'Paint frames='))
    result.update({'Input queue peak':peak,'Heartbeat median interval guest ms':median(intervals),
                   'Heartbeat median RTT guest ms':median(beats),'Heartbeat max RTT guest ms':max(beats),
                   'Unexpected drops before pause':drops})
    if fps:
        count=sum(r['frames'] for r in paints)
        result['Camera loss to authorized event s']=by['fault']['seconds']
        result['Two views mean FPS per guest second']=mean(fps)
        clock=[r['frames']/r['seconds'] for r in entries if r['event']=='orbit']
        if clock:result['Two views mean FPS per host second']=mean(clock)
        for key in ('draw','copy'):
            result[key+' guest ms per paint']=2*sum(r[key] for r in paints)/count
        result['Mean paint guest ms']=result['draw guest ms per paint']+result['copy guest ms per paint']
        result['Peak paint guest ms']=2*max(r['peak'] for r in paints)
    if 'delay' in by:result['Drops in 8.8 s pause']=by['delay']['offline']
    return {k:round(v,3) for k,v in result.items() if v is not None}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folders',nargs='+',type=Path)
    data={p.name:metrics(p) for p in parser.parse_args().folders}
    print('| Measurement | '+' | '.join(data)+' |')
    print('|---|'+'---:|'*len(data))
    for key in dict.fromkeys(k for result in data.values() for k in result):
        print('| '+key+' | '+' | '.join(str(result.get(key,'—')) for result in data.values())+' |')
