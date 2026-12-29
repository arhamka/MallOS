"""Collect only measured public performance rows and stage times."""
import json
from pathlib import Path
import re

EXPECTED=("oracle build regression stress images restored account-test issued-accounts "
          "pointer-test gtk m5-integration m6-integration raster scheduler shell_test "
          "twin_test orbit_test hd_test resource_test display_latency reproducible unchanged theme_test").split()


def collect(accel):
    base=Path("build")/("m7-final-"+accel)
    stages=[row.split() for row in (base/"progress.txt").read_text().splitlines()]
    if [row[1] for row in stages]!=EXPECTED or not all(row[2]=="passed" for row in stages):
        raise ValueError("Incomplete acceptance suite")
    data=(base/"orbit_test.log").read_text()
    rows=re.findall(r"PASS (\d+) active node (\d+) performance=(\d+) (\d+) frames "
                    r"in ([.\d]+)s ([.\d]+) FPS ([.\d]+) ms/frame raster mean/max ([.\d]+)/(\d+) guest ms",data)
    if [r[:3] for r in rows]!=[("1","2","0"),("2","2","0"),("2","3","0"),("2","2","1"),("2","3","1")]:
        raise ValueError("Incomplete orbit samples")
    ui=(base/"display_latency.log").read_text()
    timing=re.search(r"PASS input to visible title ms (\[.*?\]), median ([.\d]+)",ui)
    if not timing or "dropped=0 " not in ui:
        raise ValueError("Missing latency or input evidence")
    return dict(completed_utc={name:t for t,name,_ in stages},
                orbit_rows=[list(map(float,r)) for r in rows],
                orbit_columns="active node performance frames seconds fps ms_per_frame raster_mean_ms raster_max_ms".split(),
                fps=[float(r[5]) for r in rows],latency_ms=json.loads(timing[1]),
                median_ms=float(timing[2]),secure_s=float(re.search(r"launch to secure ([.\d]+)s",ui)[1]))


if __name__=="__main__":
    data={a:collect(a) for a in ("kvm","tcg")}
    output=Path("docs/evidence/m72")
    for accel in data:
        trials=Path("build")/accel/"scheduler/trials.json"
        if not all(len(rows)==3 for rows in json.loads(trials.read_text()).values()):
            raise ValueError("Missing scheduler trials")
        (output/f"scheduler-{accel}.json").write_bytes(trials.read_bytes())
    (output/"performance.json").write_text(json.dumps(data,indent=2)+"\n")
