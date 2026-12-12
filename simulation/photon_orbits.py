"""Schwarzschild null orbits in a ray's own plane, G=c=1."""
from dataclasses import dataclass
from math import cos, isfinite, pi, sin, sqrt

import numpy as np


@dataclass
class Orbit:
    b: float
    status: str
    # Columns: phi, u=1/r, du/dphi. For radial rays du/dphi is undefined.
    samples: np.ndarray
    max_residual: float | None

    @property
    def steps(self):
        return len(self.samples) - 1

    @property
    def angle(self):
        return float(self.samples[-1, 0])


def rk4(u, v, h, mass):
    """Advance both variables without taking a square root at periapsis."""
    def force(x):
        return x * (3 * mass * x - 1)

    a1 = force(u)
    v2, a2 = v + h*a1/2, force(u + h*v/2)
    v3, a3 = v + h*a2/2, force(u + h*v2/2)
    v4, a4 = v + h*a3, force(u + h*v3)
    return (u + h*(v + 2*v2 + 2*v3 + v4)/6,
            v + h*(a1 + 2*a2 + 2*a3 + a4)/6)


def integrate(b, u, v, mass=1., h=.005, limit=10000):
    if not (all(map(isfinite, (mass, b, u, v, h))) and mass >= 0 and b > 0
            and 0 <= 2*mass*u < 1 and u >= 0 and 0 < h <= .2 and limit > 0):
        raise ValueError("invalid initial state or integration settings")
    # Resolve even an almost radial plunge in multiple steps.
    if mass:
        h = min(h, .025*b/mass)
    history = [(0., u, v)]
    status = "unresolved"
    for i in range(limit):
        un, vn = rk4(u, v, h, mass)
        step = h
        if un <= 0 or 2*mass*un >= 1:
            capture = un > 0
            status = "captured" if capture else "escaped"
            # Re-integrate a fractional last step. Linear interpolation would
            # introduce a second-order error into fourth-order deflections.
            lo, hi = 0., h
            for _ in range(48):
                mid = (lo+hi)/2
                um, _ = rk4(u, v, mid, mass)
                crossed = 2*mass*um >= 1 if capture else um <= 0
                if crossed:
                    hi = mid
                else:
                    lo = mid
            step = (lo+hi)/2
            un, vn = rk4(u, v, step, mass)
            un = .5/mass if capture else 0.
        history.append((i*h+step, un, vn))
        u, v = un, vn
        if status != "unresolved":
            break
    samples = np.asarray(history)
    u, v = samples[:, 1:].T
    residual = np.abs(b*b * (v*v + u*u*(1-2*mass*u)) - 1)
    return Orbit(b, status, samples, float(residual.max()))


def from_infinity(b, **settings):
    if b <= 0:
        raise ValueError("b must be positive; use from_camera for radial rays")
    return integrate(b, 0., 1./b, **settings)


def from_camera(radius, alpha, mass=1., **settings):
    """Static observer. Alpha measured from the inward radial direction."""
    if not (isfinite(radius) and radius > 2*mass >= 0 and 0 <= alpha <= pi):
        raise ValueError("observer must be outside the horizon, 0 <= alpha <= pi")
    if alpha in (0., pi):
        capture = alpha == 0 and mass > 0
        end = .5/mass if capture else 0.
        # A flat inward ray passes through the origin and leaves at phi=pi.
        phi = pi if alpha == 0 and mass == 0 else 0.
        points = np.array([[0., 1/radius, np.nan], [phi, end, np.nan]])
        return Orbit(0., "captured" if capture else "escaped", points, None)
    # Unit local energy: E=sqrt(f), L=r sin(alpha), dr/dlambda=-E cos(alpha).
    b = radius*sin(alpha)/sqrt(1-2*mass/radius)
    v = 0. if alpha == pi/2 else cos(alpha)/b
    return integrate(b, 1/radius, v, mass, **settings)
