"""Compare the actual compute shader with double precision RK4."""
import csv
import math
import subprocess
from pathlib import Path
from photon_orbits import from_camera, from_infinity

root = Path(__file__).resolve().parents[1]
bc = math.sqrt(27)
cases = []
for b in [3, 4.9, 6, 7, 8, 11, bc-1e-5, bc+1e-5]:
    cases.append((from_infinity(b, limit=8192), 8192))
for a in [0, 0.1, .4, 1.5, 2.7, math.pi]:
    cases.append((from_camera(20, a, limit=8192), 8192))
cases.append((from_infinity(7, limit=2), 2))
rows = []
for ray, budget in cases:
    _, u, v = ray.samples[0]
    if ray.b == 0:
        v = 1 if ray.status == "captured" else -1
    rows.append(f"{ray.b} {u} {v} {budget}")
for i in range(-100, 101):
    b = bc + i*1e-6
    rows.append(f"{b} 0 {1/b} 8192")
run = subprocess.run(["bash","scripts/run.sh","--rays"],cwd=root, input="\n".join(rows),
                     stdout=subprocess.PIPE, text=True,check=True)
out = [list(map(float,line.split()[1:])) for line in run.stdout.splitlines() if line.startswith("RAY ")]
assert len(out) == len(rows)
path = root/"outputs/validation/gpu.csv"
with path.open("w") as f:
    writer = csv.writer(f)
    writer.writerow(["b","u0","budget","cpu","gpu","cpu_phi","gpu_phi","delta","residual","steps"])
    for (ray,budget),(code,angle,res,steps) in zip(cases,out):
        kind = ["unresolved","captured","escaped"][int(code)]
        err = abs(ray.angle-angle)
        writer.writerow([ray.b,ray.samples[0,1],budget,ray.status,kind,ray.angle,angle,err,res,steps])
        if abs(ray.b-bc) >= .001:
            assert kind == ray.status and err < .001 and res < 1e-4, (ray.b,kind,err,res)
boundary = out[len(cases):]
shift = max(abs(i-100) for i,r in enumerate(boundary) if i==100 or r[0]!=(1 if i<100 else 2))
print("GPU comparison passed. Outermost sampled critical disagreement [M]",shift*1e-6)
with path.with_name("boundary.csv").open("w") as f:
    csv.writer(f).writerows([[i-100,*r] for i,r in enumerate(boundary)])

# Repeat the same noncritical reference cases at the two benchmark steps.
import os
with path.with_name("step_errors.csv").open("w") as f:
    writer=csv.writer(f)
    writer.writerow(["step","max_angle_error","max_residual","classification_errors"])
    for h in [.035,.015]:
        run=subprocess.run(["bash","scripts/run.sh","--rays"],cwd=root,
                           input="\n".join(rows[:6]),stdout=subprocess.PIPE,
                           text=True,check=True,env={**os.environ,"EH_STEP":str(h)})
        rays=[list(map(float,line.split()[1:])) for line in run.stdout.splitlines() if line.startswith("RAY ")]
        assert len(rays)==6
        errors=[abs(ray.angle-val[1]) for (ray,_),val in zip(cases,rays)]
        failed=sum(ray.status!=["unresolved","captured","escaped"][int(val[0])]
                   for (ray,_),val in zip(cases,rays))
        writer.writerow([h,max(errors),max(r[2] for r in rays),failed])
        assert failed==0 and max(errors)<.001
