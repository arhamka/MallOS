"""Boot the real scheduler modes without a NIC and validate measured service."""
from pathlib import Path
import json
import os
import re
import shutil
import statistics
import subprocess
import tempfile
import time

from mallfs import create
from qemu import command, data_drive, OVMF

MODES=("fcfs","rr","mlfq")
LOADS=("CPU","Mixed","Periodic")
SERVICE=((60,)*6,(144,96,6,16,12,6),(20,9,14,10,8,6))
SLEEP=((0,)*6,(0,0,0,63,66,70),(162,112,72,36,112,55))


def trial(mode,folder,trial_id):
    with tempfile.TemporaryDirectory() as tmp:
        tmp=Path(tmp)
        variables=tmp/"vars.fd"
        shutil.copyfile(OVMF/"OVMF_VARS_4M.fd",variables)
        disk=tmp/"data.raw"
        create(disk)
        cmd=command(Path(f"build/bench-{mode}.img"),variables)+data_drive(disk)
        serial=folder/f"{mode}-{trial_id}.log"
        reset=tmp/"reset.log"
        serial.write_text("")
        cmd+=["-display","none","-serial",f"file:{serial}","-d","cpu_reset","-D",str(reset)]
        with subprocess.Popen(cmd) as vm:
            try:
                deadline=time.monotonic()+65
                while True:
                    log=serial.read_text(errors="replace")
                    if "PANIC" in log or vm.poll() is not None or time.monotonic()>deadline:
                        fault="triple fault" if "triple fault" in reset.read_text().lower() else (
                            "panic" if "PANIC" in log else "shutdown or reset" if vm.poll() is not None else "deadline")
                        raise RuntimeError(f"{mode} {fault}\n{log[-1300:]}")
                    if "PASS Scheduler comparison complete" in log:
                        break
                    time.sleep(.08)
            finally:
                vm.terminate()
                try:
                    vm.wait(4)
                except subprocess.TimeoutExpired:
                    vm.kill()
                    vm.wait(4)
    rows=[]
    for line in log.splitlines():
        if "] LAB " in line or "] JOB " in line:
            row={k:int(v) for k,v in re.findall(r"(\w+)=(\d+)",line)}
            if "] LAB " in line:
                rows.append(dict(row,jobs=[]))
            else:
                rows[-1]["jobs"].append(row)
    assert len(rows)==3
    for w,r in enumerate(rows):
        jobs=r["jobs"]
        assert len(jobs)==6 and r["workload"]==w and r["mode"]==MODES.index(mode)+1
        assert r["ticks"]==max(j["finish"] for j in jobs)==sum(SERVICE[w])+r["idle"]
        assert r["switches"]>=7
        for i,j in enumerate(jobs):
            assert j["id"]==i and j["response"]<=j["maxgap"]<=j["wait"]
            assert j["service"]==SERVICE[w][i] and j["finish"]==j["wait"]+j["service"]+SLEEP[w][i]
        if not w:
            assert r["idle"]==0
            if mode=="fcfs":
                assert [j["response"] for j in jobs]==list(range(0,360,60))
            elif mode=="rr":
                assert [j["response"] for j in jobs]==list(range(0,24,4))
            else:
                assert max(j["maxgap"] for j in jobs)<128
    return rows


def summarize(r):
    jobs=r["jobs"]
    speed=[(j["finish"]-j["wait"])/j["finish"] for j in jobs]
    return [*(statistics.mean(j[k] for j in jobs)*2 for k in ("wait","finish","response")),
            3000/r["ticks"],100*(1-r["idle"]/r["ticks"]),r["switches"],
            sum(speed)**2/(len(speed)*sum(x*x for x in speed)),
            2*max(j["maxgap"] for j in jobs),sum(j["maxgap"]>128 for j in jobs),
            2*jobs[-1]["response"]]


def render(accel,folder,results):
    table=["| Load | Policy | Wait ms | Turn ms | Response ms | Jobs/s | Busy % | Switches | Jain | Max gap ms | Long waits | Last response ms |",
           "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for w,load in enumerate(LOADS):
        for mode,series in results.items():
            values=[statistics.mean(col) for col in zip(*(summarize(r[w]) for r in series))]
            table.append(f"| {load} | {mode.upper()} | "+" | ".join(f"{v:.3f}" if j==6 else f"{v:.1f}" for j,v in enumerate(values))+" |")
    print("\n".join(table))
    (folder/"results.md").write_text("\n".join(table)+"\n")
    print(f"PASS {accel} 9 independent boots, 27 schedules, 162 jobs and service conservation")
    chart=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 940 300" width="940" height="300">',
           '<rect width="940" height="300" rx="18" fill="#101b2d"/>',
           '<g font-family="DejaVu Sans, sans-serif" font-size="17" fill="#edf6ff">',
           f'<text x="26" y="40" font-size="23">Mixed workload  /  {accel.upper()}  /  three boots per policy</text>']
    for column,(key,title) in enumerate(((2,"Mean response, ms"),(1,"Mean turnaround, ms"),(5,"Switches"))):
        x=26+column*306
        chart.append(f'<text x="{x}" y="84" fill="#b1c2db">{title}</text>')
        data=[statistics.mean(summarize(run[1])[key] for run in series) for series in results.values()]
        for j,(mode,v,ink) in enumerate(zip(MODES,data,("#ffaa72","#81b8ff","#5eead4"))):
            y=126+53*j
            w=155*v/max(data)
            chart.extend((f'<text x="{x}" y="{y}">{mode.upper()}</text>',
                          f'<rect x="{x+65}" y="{y-16}" width="{w:.1f}" height="20" rx="4" fill="{ink}"/>',
                          f'<text x="{x+74+w:.1f}" y="{y}">{v:.1f}</text>'))
    chart.append('<text x="26" y="279" fill="#b1c2db" font-size="15">Zero baseline in each panel. Times use delivered 2 ms guest ticks.</text></g></svg>')
    (folder/"mixed.svg").write_text("\n".join(chart)+"\n")


if __name__=="__main__":
    accel=os.getenv("ACCEL","auto")
    folder=Path("build")/accel/"scheduler"
    folder.mkdir(parents=True,exist_ok=True)
    results={mode:[trial(mode,folder,i) for i in range(3)] for mode in MODES}
    (folder/"trials.json").write_text(json.dumps(results,indent=2)+"\n")
    render(accel,folder,results)
