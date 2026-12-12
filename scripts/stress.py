"""Run both render paths for three minutes, including GL context teardown."""
import json
import os
from pathlib import Path
import subprocess
import numpy as np

root=Path(__file__).resolve().parents[1]
out=root/"outputs/validation"
tasks={}
for name, mode in (("glsl","Release"),("cuda","CUDA")):
    env=dict(os.environ,MODE=mode)
    env.pop("EH_CUDA",None)
    if mode=="CUDA":
        env["EH_CUDA"]="1"
    tasks[name]=subprocess.Popen(["bash","scripts/run.sh","--stress-transport"],env=env,cwd=root)
summary={}
for name,task in tasks.items():
    rc=task.wait()
    data=np.loadtxt(out/f"{name}-stress.csv",delimiter=",",skiprows=1)
    summary[name]=dict(returncode=rc,seconds=data[-1,0],frames=int(data[-1,1]),
                       peak_rss_kib=int(max(data[:,2])),end_rss_kib=int(data[-1,2]),
                       max_sampled_unresolved_pct=max(data[:,6]))
print(summary)
(out/"stress-summary.json").write_text(json.dumps(summary,indent=2)+"\n")
if any(r["returncode"] or r["seconds"]<180 for r in summary.values()):
    raise SystemExit(1)
