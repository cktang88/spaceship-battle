"""Read-only checks for Propulsion.md, using SI units and the recorded pose.
Run from the repository root with OPENBLAS_NUM_THREADS=1 python3 -B design/review/propulsion.py
"""
from itertools import product
from pathlib import Path
import csv
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
DRIVE = ROOT / "design/engineering/drive"
sys.path[:0] = [str(ROOT / "src"), str(DRIVE)]
import dynamics as d

M = d.c.dry
R = d.c.bays["sound", 5]
B = np.array([-4163., -75., 0.])
RADIUS = 1011.
BOX = .5*np.array([d.c.length, d.c.height, d.c.width])
CORNERS = BOX*np.array(list(product([-1, 1], repeat=3)))


def check_outlets():
    with (DRIVE / "mounts.csv").open() as f:
        faces = [r for r in csv.DictReader(f) if r["hull"] == "sound" and r["detail"] == "2"]
    assert len(faces) == 11
    pos = np.array([[float(r[axis+"_m"]) for axis in "xyz"] for r in faces])
    size = np.array([max(float(r["r_y_m"]), float(r["r_z_m"])) for r in faces])
    assert max(d.norm(pos-B)+size) <= RADIUS
    assert d.norm(d.Motion([279.]).w[0])*d.norm(BOX) <= 200
    return max(d.norm(pos-B)+size)


def box_max(a, b):
    """The norm is convex over the hull box. A corner attains the maximum."""
    return np.maximum.reduce([d.norm(a+np.cross(b, x)) for x in CORNERS])


def stern(t, m, h):
    """Lower bound for moving feed, arbitrary direction at all eleven outlets."""
    g = m.F/M
    # At any outlet r the virtual velocity s + y cross r has norm at most 1.
    # Both endpoint fields satisfy the bound, hence so does any convex blend.
    y0 = np.array([0., .71, -1.])
    y0 /= RADIUS*d.norm(y0)
    e = np.array([1., 0., 0.])
    u = -np.cross(y0, B) - e
    k = np.clip((298-t)/11, 0, 1)[:, None]
    dk = -((t>287) & (t<298)).astype(float)[:, None]/11
    s, y = e+k*u, k*y0
    ds = dk*u + np.cross(m.w, s)
    dy = dk*y0 + np.cross(m.w, y)
    dry = h*np.sum(d.dot(s, m.F) + d.dot(y, m.T))
    feed = h*R*np.minimum(0, d.dot(s, g)-np.abs(np.cross(g, y))@BOX).sum()
    initial = R*200*box_max(s[:1], y[:1])[0]
    rate = h*R*box_max(ds, dy).sum()
    parts = np.array([dry, feed, -initial, -400*rate])
    impulse = parts.sum()
    assert impulse-100*rate > 0
    work = impulse**2/(2*R)
    fast = (impulse-100*rate)**2/(2*R)
    w0 = d.Motion([279.]).w[0]
    credit = .5*w0@(d.c.I*w0) + .5*R*200**2 + 400*R*h*d.norm(g).sum()
    assert work-credit > 550e15 and fast > 518e15
    # Auxiliary point-thrust model without stored feed momentum.
    cross = np.cross(B, m.F)
    q = np.clip(d.dot(cross, m.T)/d.dot(cross, cross), 1, 1+R/M)
    floor = np.maximum(d.norm(m.F), d.norm(m.T-q[:, None]*cross)/RADIUS)
    ideal = (h*floor.sum())**2/(2*R)
    print("Weighted impulse components (TN s)", np.round(parts/1e12, 6))
    print(f"Stern (PJ)  moving feed {work/1e15:.6f}  credits ≤ {credit/1e15:.4f}"
          f"  faster feed {fast/1e15:.4f}  ideal point thrust {ideal/1e15:.4f}")
    return work


def shoulders(t, m, h):
    """Constructive four-jet comparison with instantaneous centred feed."""
    pads = d.PADS
    g = m.F/M
    trim = np.einsum("nj,ijk->nik", m.T, d.pad_map(pads))
    mass = np.full(len(t), float(M+R))
    # Fixed speed means the fraction of total impulse equals the fraction of
    # feed consumed. Update mass at interval midpoints to self-consistency.
    for _ in range(8):
        jets = mass[:, None, None]*g[:, None, :]/len(pads) + trim
        force = d.norm(jets).sum(axis=1)
        part = force/force.sum()
        updated = M + R*(1-np.cumsum(part)+part/2)
        err = np.max(abs(updated-mass))
        mass = updated
    assert err < .1
    assert abs(jets.sum(axis=1) - mass[:, None]*g).max() < 5
    assert abs(np.cross(pads, jets).sum(axis=1)-m.T).max() < 10
    speed = h*force.sum()/R
    work = .5*R*speed**2
    peak = .5*force.max()*speed
    largest = d.norm(jets).max()
    assert work/.99 < 480e15 and peak/.99 < 60e15
    assert largest > d.Q*d.PAD_AREA*d.USABLE
    print(f"Shoulders  {speed/1000:.6f} km/s  {work/1e15:.6f} PJ  {peak/1e15:.5f} PW"
          f"  {largest/1e9:.4f} GN  {largest/d.Q:.0f} m² at 5 MPa")
    return work


if __name__ == "__main__":
    print(f"Outlet enclosure ≤ {check_outlets():.4f} m")
    values = []
    for dt in (.01, .001, .00025):
        grid = 279+dt*(.5+np.arange(round(28/dt)))
        state = d.Motion(grid)
        print("Midpoint step (s)", dt)
        values.append([stern(grid, state, dt), shoulders(grid, state, dt)])
    assert np.ptp(values, axis=0).max() < .001e15
