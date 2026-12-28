"""Summarize one complete, unabridged acceptance trace per accelerator."""
from collections import Counter
from datetime import datetime
import json
from pathlib import Path
from statistics import median
import sys


def require(condition, message):
    if not condition:
        raise ValueError(message)


def extent(values):
    low,high=min(values),max(values)
    return str(low) if low==high else f"{low}–{high}"


def summarize(path):
    events=[json.loads(s) for s in path.read_text().splitlines()]
    types=[e["event"] for e in events]
    require(types[:2]==["start","initial"] and types[-3:]==["end","presence","audit"],
            "Missing completion or audit evidence")
    require(types.count("restart")==1 and all(t in ("sample","restart") for t in types[2:-3]),
            "Unexpected restart or sample sequence")
    first=events[0]
    end,presence,audit=events[-3:]
    points=[e for e in events if e["event"]=="sample"]
    last=points[-1]
    rows=[first]+points
    elapsed=end["seconds"]
    require(first["devices"]==76 and len(first["nodes"])==6,"Wrong deployment")
    require(elapsed>=3600 and last["seconds"]>=3600 and len(points)==end["turns"],
            "Not a full hour of activity")
    require(datetime.fromisoformat(end["end_utc"])>datetime.fromisoformat(first["start_utc"]),
            "Invalid UTC dates")
    require(audit["prefix_preserved"] and audit["replay"] and not presence["unexpected_outages"],
            "Audit or availability failure")
    require(presence["expected_stale_samples"]>0 and events[types.index("restart")]["station"]==6,
            "Missing WS-06 timeout")
    actions=Counter({int(k):v for k,v in audit["actions"].items()})
    require(actions[8]==6 and actions[24]==actions[25]==audit["commands"]==last["issued"] and
            actions[30] and actions[36] and actions[35] and actions[21]>=2 and
            not any(actions[i] for i in (9,11,12,15,17,31)), "Unexpected audit actions")
    require(sum(actions.values())==audit["records"],"Inconsistent record totals")
    for previous,current in zip(rows,points):
        require(current["seconds"]>previous.get("seconds",0) and
                all(current["field"][k]>previous["field"][k] for k in ("reports","frames")),
                "Activity stopped")
    for r in rows:
        require(r["core"]["online"]==r["core"]["sessions"]==5 and r["metrics"]["online"]==76,
                "Missing live endpoint")
        require(not any((r["core"]["failures"],r["core"]["stale"],r["field"]["rejected"],
                         r["capacity"]["failed"],r["capacity"]["journal_errors"])), "Service failure")
        require(len(r["services"])==6 and all(s["apps"]==1 and not
                any(s[k] for k in ("channels","messages","mappings","dropped")) for s in r["services"]),
                "Resource fault")
    def delta(group,key):
        return last[group][key]-first[group][key]
    def spans(key):
        return " / ".join(extent([r["services"][i][key] for r in rows]) for i in range(6))
    def triple(values):
        return " / ".join(f"{v:.2f}" for v in (min(values),median(values),max(values)))
    fps=[r["orbit"]["fps"] for r in points]
    table={
        "UTC start":first["start_utc"],"UTC end":end["end_utc"],"Monotonic seconds":f"{elapsed:.3f}",
        "Orbits and camera loss/restore cycles":len(points),
        "New field reports":delta("field","reports"),"New synthetic frames":delta("field","frames"),
        "Core RX / TX counter increases":f'{delta("core","rx")} / {delta("core","tx")}',
        "State events / new cases":f"{actions[20]} / {actions[21]}",
        "Commands / outcomes":f"{actions[24]} / {actions[25]}",
        "Schedule edits / stock additions / removals":f"{actions[30]} / {actions[35]} / {actions[36]}",
        "WS-06 stale samples in restart window":presence["expected_stale_samples"],
        "Observed delivery ms, min / median / max":triple([1000*r["latency"] for r in points]),
        "Orbit FPS, min / median / max":triple(fps),
        "Effective ms per frame, min / median / max":triple([1000/x for x in fps]),
        "Aggregate QEMU RSS, MiB":extent([r["rss_mib"] for r in rows]),
        "Core outbound queue counter":extent([r["metrics"]["queued"] for r in rows]),
        "Input high water":max(s["input_peak"] for r in rows for s in r["services"]),
        "Free MallFS blocks, start / last":f'{first["capacity"]["free"]} / {last["capacity"]["free"]}',
        "MallDB records, start / replay":f'{first["core"]["records"]} / {audit["records"]}',
        "Guest free physical pages":spans("free"),"Kernel heap bytes":spans("heap"),
        "User break allocation bytes":spans("user_bytes"),"File descriptors":spans("descriptors"),
        "Sockets":spans("sockets"),"Dropped input events":spans("dropped"),
    }
    return first["accelerator"],table


if __name__=="__main__":
    reports=dict(summarize(Path(arg)) for arg in sys.argv[1:])
    require(len(sys.argv)==3 and set(reports)=={"kvm","tcg"},"Supply one KVM and one TCG run")
    print("| Measurement | KVM | TCG |\n|---|---|---|")
    for key,value in reports["kvm"].items():
        print(f'| {key} | {value} | {reports["tcg"][key]} |')
