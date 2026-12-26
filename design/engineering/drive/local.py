"""Adversarial lower and upper bounds for the eleven stern mounts alone.

A geometric lower bound uses virtual work. An independent upper bound is an
explicit set of forces. Neither needs a nozzle wall stress assumption.
"""
from __future__ import annotations

import warnings
from math import atan, cos, degrees, pi, radians, sin, tan

import numpy as np
from scipy.optimize import OptimizeWarning, linprog

from dynamics import USABLE, norm


def lp(*args, **kwargs):
    # SciPy forwards the thread count to HiGHS.
    with warnings.catch_warnings():
        warnings.filterwarnings("ignore", message="Unrecognized options detected.*threads",
                                category=OptimizeWarning)
        return linprog(*args, **kwargs, method="highs-ds",
                       options={"threads": 1, "presolve": False, "maxiter": 3000,
                                "dual_feasibility_tolerance": 1.e-9,
                                "primal_feasibility_tolerance": 1.e-9})


def matrix(points):
    """Force and torque per vector, in TN and 10^15 N m."""
    return np.hstack([np.vstack([np.eye(3), np.cross(r/1000., np.eye(3)).T])
                      for r in points])


def unconstrained(ship, target):
    """Minimum maximum MN per active square metre, permitting full reversal.

    Relax each unit ball to a cube, then cut it by supporting planes through
    the previous best force directions. The dual inequality is valid even
    when the relaxation is coarse. The primal witness uses Euclidean norms.
    """
    n = len(ship.A)
    G = matrix(ship.r)*np.repeat(USABLE*ship.A/1.e6, 3)
    eq = np.column_stack([G, np.zeros(6)])
    cost = np.eye(3*n+1)[-1]
    cuts = np.vstack([np.eye(3*n), -np.eye(3*n)])
    for _ in range(80):
        result = lp(cost, np.column_stack([cuts, -np.ones(len(cuts))]), np.zeros(len(cuts)),
                    eq, target, bounds=(None, None))
        if not result.success:
            raise ArithmeticError(result.message)
        trial = result.x[:-1]
        trial += np.linalg.lstsq(G, target-G@trial, rcond=None)[0]
        forces = trial.reshape(n, 3)
        size = norm(forces)
        high = size.max()
        d = result.eqlin.marginals
        low = (d@target)/norm((G.T@d).reshape(n, 3)).sum()
        if high-low < high*2.e-5 and np.max(np.abs(G@trial-target))<1.e-9:
            return low, high, forces*ship.A[:, None]*USABLE/1.e6, d
        new = []
        for i in np.flatnonzero(size>low*(1.+1.e-6)):
            a = np.zeros(3*n)
            a[3*i:3*i+3] = forces[i]/size[i]
            new.append(a)
        cuts = np.vstack([cuts, new])
    raise ArithmeticError("Local force witnesses failed to converge")


def cone(points, target, facets=32):
    """Bracket the common half-angle with no upper force limit.

    A positive combination of generators around an inscribed polygon is a
    true forward-cone solution. The polygon contains a circle scaled by
    cos(pi/facets). Test a separating direction for the lower bound.
    """
    if target[0]<=0:
        return None, None, None, None
    G = matrix(points).reshape(6, len(points), 3)
    angle = 2.*pi*np.arange(facets)/facets
    y, z = np.cos(angle), np.sin(angle)

    def polygon(a):
        d = np.array([np.full_like(y, cos(a)), sin(a)*y, sin(a)*z])
        return (G@d).reshape(6, -1)

    low, high = 0., pi/2.
    for _ in range(25):
        mid = .5*(low+high)
        B = polygon(mid)
        s = lp(-target, B.T, np.zeros(B.shape[1]), bounds=(-1., 1.))
        if not s.success:
            raise ArithmeticError(s.message)
        if target@s.x > 1.e-9:
            low = mid
        else:
            high = mid
    high += radians(.0001)
    low -= radians(.0001)
    outer = polygon(high)
    s = lp(np.ones(outer.shape[1]), A_eq=outer, b_eq=target)
    if not s.success or np.min(s.x)<-1.e-8 or np.max(np.abs(outer@s.x-target))>1.e-7:
        raise ArithmeticError("Failed upper angle witness")
    inner = polygon(low)
    # Finite LP precision allowed. Add a negative multiple of the common
    # axial row so every ray has a nonpositive dot product with the witness.
    d = lp(-target, inner.T, np.zeros(inner.shape[1]), bounds=(-1., 1.)).x
    d[0] -= (max(0., np.max(inner.T@d))+1.e-11)/cos(low)
    if np.max(inner.T@d)>0. or d@target<=0.:
        raise ArithmeticError("Failed lower angle witness")
    vectors = np.array([np.full_like(y, cos(high)), sin(high)*y, sin(high)*z])
    witness = s.x.reshape(len(points), facets)@vectors.T
    return degrees(atan(cos(pi/facets)*tan(low))), degrees(high), witness, d


def validate(ship, target, low, high, witness, dual, left, right, aim, separator):
    """Independently check all force equilibria and virtual-work inequalities."""
    B = matrix(ship.r)
    weight = USABLE*ship.A/1.e6
    lower = dual@target/(weight@norm((B.T@dual).reshape(-1, 3)))
    upper = max(norm(witness)/weight)
    if (norm(B@witness.ravel()-target)>1.e-8 or abs(lower-low)>1.e-7
            or abs(upper-high)>1.e-7 or not 0.<low<=high<low+.001):
        raise ArithmeticError("Invalid load interval")
    if target[0]<=0:
        if left is not None or right is not None:
            raise ArithmeticError("Nonforward target assigned a forward solution")
        return
    if not 0.<left<=right<90. or right-left>.05:
        raise ArithmeticError("Invalid angular interval")
    # No vector within the smaller circular cone can give positive work
    # on this virtual displacement. The target must do positive work.
    d = (B.T@separator).reshape(-1, 3)
    if (separator@target<=0. or
            max(d[:, 0]+tan(radians(left))*norm(d[:, 1:]))>1.e-9):
        raise ArithmeticError("Invalid lower angle separator")
    if (norm(B@aim.ravel()-target)>1.e-7 or
            max(cos(radians(right))*norm(aim[:, 1:])-sin(radians(right))*aim[:, 0])>1.e-8):
        raise ArithmeticError("Invalid upper angle allocation")
