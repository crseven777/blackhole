"""Independent float64 polar Kerr solver and transfer regression tests."""
import argparse
from functools import lru_cache
import json
from math import cos, sin, sqrt, radians, tan, pi
from pathlib import Path
import numpy as np
from scipy.integrate import solve_ivp
from PIL import Image

OUT = Path(__file__).resolve().parents[1]/"outputs/validation"


@lru_cache(None)
def reference(spin, elevation, inner, x, y):
    """Use Boyer–Lindquist theta,p_theta,phi, not the GPU's sphere vector."""
    a, r, theta = -spin, 48., radians(90-elevation)
    sine, cosine = sin(theta), cos(theta)
    delta = r*r-2*r+a*a
    sigma = r*r+a*a*cosine**2
    area = (r*r+a*a)**2-a*a*delta*sine**2
    screen = 2*tan(radians(16))/101
    dx, dy = x*screen, y*screen
    inv = 1/sqrt(1+dx*dx+dy*dy)
    angular = sqrt(area/sigma)*sine*inv*dx
    energy = sqrt(sigma*delta/area)+2*a*r*angular/area
    ell = angular/energy
    pt = -sqrt(sigma)*inv*dy/energy
    q = pt*pt + cosine**2*((ell/sine)**2-a*a)
    carter = q+(ell-a)**2
    c = a*a-a*ell
    horizon = 1+sqrt(1-a*a)

    def flow(_, state):
        u, up, th, polar, _, _ = state
        st, ct = sin(th), cos(th)
        # Cut off the coordinate singularities outside the emitting region.
        ratio = (1+c*u*u)/max(.001,1-2*u+a*a*u*u)
        return (up, 2*c*u*(1+c*u*u)-carter*u*(1-3*u+2*a*a*u*u),
                polar, ct*(ell*ell/(st**3)-a*a*st),
                ell/(st*st)+a*(ratio-1),
                (1/max(u, .008)**2+a*a)*ratio+a*ell-a*a*st*st)

    def capture(_, z):
        return z[0]-1/(horizon+.001)

    def escape(_, z):
        return z[0]

    def crossing(_, z):
        return z[2]-pi/2

    capture.terminal = escape.terminal = True
    start = (1/r, inv*sqrt(sigma*delta)/(r*r*energy),theta,pt,0.,0.)
    sol = solve_ivp(flow,(0,20),start,method="DOP853",events=(capture,escape,crossing),
                    rtol=2e-11,atol=1e-12)
    if sol.status != 1:
        raise RuntimeError(sol.message)
    _, _, th, _, phi, _ = sol.y[:,-1]
    sky = (2,np.array([sin(th)*cos(phi),sin(th)*sin(phi),cos(th)]),0)
    end = (1,np.zeros(3),0) if sol.t_events[0].size else sky
    for i,(u,_,_,_,ph,t) in enumerate(sol.y_events[2]):
        if 1/25<=u<=1/inner:
            return end, (3+i,np.array([cos(ph)/u,sin(ph)/u,-ell]),t)
    return end,end


def require(flag, what):
    if not flag:
        raise ValueError(what)


def check(backend):
    table=np.loadtxt(OUT/f"{backend}-rays.csv",delimiter=",",skiprows=1)
    require(table.shape==(420,14) and np.isfinite(table).all(),"missing or nonfinite rays")
    errors=[]
    for row in table:
        a,e,rin,disk,x,y,code=row[:7]
        kind,z,t=reference(a,e,rin,x,y)[int(disk)]
        delta=np.linalg.norm(row[7:10]-z)
        errors.append([kind!=code,delta if kind==2 else 0,delta if kind>=3 else 0,
                       abs(row[-1]-t) if kind>=3 else 0,row[11]])
    labels=["classification_errors","sky_chord","disk_xyz_lambda","delay_M","residual"]
    errors=np.asarray(errors)
    metrics=dict(zip(labels,errors.max(axis=0).tolist()))
    metrics["classification_errors"]=int(errors[:,0].sum())
    metrics["rays"]=len(errors)
    data=np.loadtxt(OUT/f"{backend}-transfer.csv",delimiter=",",skiprows=1).reshape(4,3,3,128,8)
    v=data[...,4:]
    require(np.isfinite(v).all() and (v>=0).all() and (v[...,3]<=1).all(),"invalid transfer")
    require((v[:,:,0,:,:3]==0).all() and (v[:,:,0,:,3]==1).all(),"zero opacity")
    metrics["transmission_error"]=float(np.max(abs(v[:,:,1,:,3]**2-v[:,:,2,:,3])))
    metrics["transfer_deltas"]=np.mean(abs(np.diff(v[:,:,2],axis=1)),axis=(0,2,3)).tolist()
    print(backend,metrics,flush=True)
    require(metrics["classification_errors"]==0,"classification mismatch")
    require(metrics["sky_chord"]<.002 and metrics["disk_xyz_lambda"]<.01,"endpoint mismatch")
    require(metrics["delay_M"]<.01 and metrics["residual"]<.001,"time or invariant drift")
    require(metrics["transmission_error"]<.0001,"Beer-Lambert failure")
    coarse,fine=metrics["transfer_deltas"]
    require(0<fine<coarse<.01,"transfer refinement")
    return metrics


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--cuda",action="store_true")
    args=parser.parse_args()
    summary={"glsl":check("glsl")}
    if args.cuda:
        summary["cuda"]=check("cuda")
        for kind in ("thin","volume"):
            a,b=[np.asarray(Image.open(OUT/f"{backend}-{kind}.png").convert("RGB"),dtype=float)
                 for backend in ("cuda","glsl")]
            mae=float(np.abs(a-b).mean())
            print(kind,"MAE",mae)
            require(mae<.5,"backend disagreement")
            summary[kind+"_mae"]=mae
    name="transport-both.json" if args.cuda else "transport-glsl.json"
    (OUT/name).write_text(json.dumps(summary,indent=2)+"\n")
