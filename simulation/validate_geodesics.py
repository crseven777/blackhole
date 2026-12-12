"""Regression tests and reproducible numerical evidence for Phase 1."""
import csv
import json
import math
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from scipy.integrate import quad, solve_ivp
from scipy.optimize import brentq

from photon_orbits import from_camera, from_infinity

OUT = Path(__file__).resolve().parents[1] / "outputs/validation"
OUT.mkdir(parents=True, exist_ok=True)
BC = math.sqrt(27)
checks = []


def check(name, measured, target, tolerance):
    error = abs(measured-target)
    checks.append(dict(name=name, value=float(measured), target=float(target),
                       error=float(error), tolerance=tolerance, passed=bool(error <= tolerance)))


def reference(b):
    # Independent adaptive DOP853 solution, ending on the outgoing zero.
    def escaped(phi, z):
        return z[0]
    escaped.direction = -1
    escaped.terminal = True
    sol = solve_ivp(lambda phi, z: (z[1], 3*z[0]**2-z[0]), (0, 40), (0, 1/b),
                    method="DOP853", rtol=2e-13, atol=1e-15, events=escaped)
    if sol.status != 1:
        raise RuntimeError(sol.message)
    return float(sol.t_events[0][0] - math.pi)


def quadrature(b):
    # Independent first integral. q is the first turning point in u.
    # Substitute u=q(1-t^2), factoring q-u to avoid subtractive cancellation.
    q = brentq(lambda u: 1/b**2-u*u*(1-2*u), 0, 1/3, xtol=1e-16)

    def integrand(t):
        u = q*(1-t*t)
        return 2*math.sqrt(q/(q+u-2*(q*q+q*u+u*u)))

    return 2*quad(integrand, 0, 1, epsabs=1e-13, epsrel=1e-13)[0]-math.pi


def validation():
    flat = from_infinity(7, mass=0)
    phi, u, _ = flat.samples.T
    check("M=0 max |b u - sin(phi)|", np.max(abs(7*u-np.sin(phi))), 0, 3e-10)
    check("M=0 deflection", flat.angle-math.pi, 0, 1e-10)
    # f=0, stationary null potential, marginal stability of timelike
    # circular orbits with L^2=r^2/(r-3), respectively.
    check("horizon", brentq(lambda r: 1-2/r, 1, 4), 2, 1e-11)
    check("photon sphere", brentq(lambda r: -2/r**3+6/r**4, 2, 5), 3, 1e-11)

    def curvature(r):
        l2 = r*r/(r-3)
        return -4/r**3 + 6*l2/r**4 - 24*l2/r**5
    check("ISCO", brentq(curvature, 4, 12), 6, 1e-11)
    circle = from_camera(3, math.pi/2, limit=4000)
    check("circular max |r-3|", max(abs(1/circle.samples[:, 1]-3)), 0, 1e-10)
    check("circular budget", circle.status == "unresolved" and circle.steps == 4000, 1, 0)
    short = from_infinity(7, limit=2)
    check("budget at b=7", short.status == "unresolved" and short.steps == 2, 1, 0)
    for alpha, expected in [(0., "captured"), (1e-8, "captured"),
                            (math.pi/2, "escaped"), (math.pi, "escaped")]:
        ray = from_camera(20, alpha)
        check(f"camera alpha={alpha:.9g} {expected}", ray.status == expected, 1, 0)
    critical_angle = math.asin(BC*math.sqrt(.9)/20)
    for sign, expected in [(-1, "captured"), (1, "escaped")]:
        ray = from_camera(20, critical_angle+sign*1e-5)
        check(f"camera boundary {expected}", ray.status == expected, 1, 0)
    lo, hi = 4., 7.
    for _ in range(34):
        mid = (lo+hi)/2
        ray = from_infinity(mid, h=.002, limit=24000)
        if ray.status == "captured":
            lo = mid
        elif ray.status == "escaped":
            hi = mid
        else:
            raise RuntimeError("critical bracket exhausted integration budget")
    check("critical b", (lo+hi)/2, BC, 2e-9)
    for b in (100, 1000, 10000):
        alpha = from_infinity(b, h=.001).angle-math.pi
        check(f"weak b={b} ratio to 4/b", alpha/(4/b), 1, 3.2/b)
    ref = quadrature(7.)
    dop = reference(7.)
    check("quadrature vs DOP853", ref, dop, 1e-11)
    table = []
    for h in (.08, .04, .02, .01, .005):
        ray = from_infinity(7, h=h)
        alpha = ray.angle-math.pi
        table.append([h, alpha, abs(alpha-ref), ray.max_residual])
    orders = np.log2(np.array(table[:-1])[:, 2]/np.array(table[1:])[:, 2])
    print("Pairwise orders vs quadrature:", orders)
    # The formal order is asymptotic. Also require monotone improvement
    # across the entire range, including the two coarsest step sizes.
    check("monotone convergence", np.all(orders > 0), 1, 0)
    check("RK4 asymptotic order", orders[-2:].mean(), 4, .2)
    deltas = np.abs(np.diff(np.asarray(table)[:, 1]))
    check("RK4 self convergence", np.log2(deltas[-2]/deltas[-1]), 4, .2)
    check("RK4 b=7 vs quadrature", table[-1][1], ref, 1e-9)
    check("RK4 b=7 vs DOP853", table[-1][1], dop, 1e-9)
    check("RK4 b=7 conservation", table[-1][-1], 0, 1e-9)
    rays = [from_infinity(b, h=.002, limit=20000)
            for b in (3., 4.9, BC-1e-5, BC+1e-5, 6., 8., 11.)]
    for ray in rays:
        check(f"b={ray.b:.7f} outcome", ray.status == ("captured" if ray.b < BC else "escaped"), 1, 0)
        check(f"b={ray.b:.7f} residual", ray.max_residual, 0, 1e-9)
    check("near-critical vs DOP853", rays[3].angle-math.pi, reference(rays[3].b), 1e-6)
    return table, rays, ref


def write_csv(name, header, rows):
    with (OUT/name).open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(header)
        writer.writerows(rows)


def plot(rays, table):
    plt.style.use("dark_background")
    fig, axes = plt.subplots(1, 2, figsize=(12, 6.8), layout="constrained", facecolor="#090f19")
    for ax, subset, span, title in zip(axes, [rays[:2]+rays[4:], rays[2:4]], [14, 8],
                                      ["Scattering and capture", "Near the critical impact parameter"]):
        ax.set(facecolor="#090f19", aspect="equal", xlim=(-span,span), ylim=(-span,span),
               xlabel="x / M", ylabel="y / M")
        ax.set_title(title, loc="left", pad=16, weight="bold")
        ax.grid(alpha=.1)
        ax.add_patch(plt.Circle((0,0),2, color="black", zorder=3))
        for r, label, ls in [(2,"Horizon","-"), (3,"Photon sphere","--"), (6,"ISCO",":")]:
            ax.add_patch(plt.Circle((0,0),r, ec="#9caabb", fill=False, ls=ls, lw=1, zorder=4))
            ax.text(0,-r-.18,label, ha="center", va="top", color="#aebccd", fontsize=8)
        for ray in subset:
            phi,u,_ = ray.samples[ray.samples[:,1]>0].T
            # Incoming rays approach from x=-infinity at y=b.
            color = "#ffab58" if ray.status=="captured" else "#68d6ff"
            ax.plot(-np.cos(phi)/u, np.sin(phi)/u, color=color, lw=1.3,
                    label=f"b = {ray.b:.6g}   {ray.status}")
        ax.legend(loc="lower left", fontsize=8, framealpha=.85)
    fig.savefig(OUT/"orbits.png", dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)
    h, _, error, residual = np.asarray(table).T
    fig, ax = plt.subplots(figsize=(7,4), layout="constrained")
    ax.loglog(h,error,"o-",label="Deflection error [rad]",color="#68d6ff")
    ax.loglog(h,residual,"s-",label="Peak invariant residual",color="#ffab58")
    ax.loglog(h,error[0]*(h/h[0])**4,"--",label="Fourth order",color="white",alpha=.6)
    ax.set(xlabel="Angular step [rad]", ylabel="Absolute error", title="RK4 convergence   /   b = 7 M")
    ax.grid(alpha=.15,which="both")
    ax.legend()
    fig.savefig(OUT/"convergence.png", dpi=160, bbox_inches="tight", pad_inches=.2)
    plt.close(fig)


if __name__ == "__main__":
    table, rays, ref = validation()
    write_csv("convergence.csv", ["h_rad","deflection_rad","abs_error_rad","max_residual"], table)
    write_csv("rays.csv", ["b","outcome","steps","end_phi","max_residual"],
              [(r.b,r.status,r.steps,r.angle,r.max_residual) for r in rays])
    write_csv("samples.csv", ["b","phi","u","du_dphi"],
              ((r.b,*row) for r in rays for row in r.samples[::10]))
    (OUT/"checks.json").write_text(json.dumps(dict(reference_b7=ref, checks=checks),
                                             indent=2, allow_nan=False)+"\n")
    plot(rays, table)
    failures = [c for c in checks if not c["passed"]]
    print(f"{len(checks)-len(failures)}/{len(checks)} checks passed")
    for failure in failures:
        print(failure)
    raise SystemExit(bool(failures))
