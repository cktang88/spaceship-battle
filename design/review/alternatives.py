"""Read-only checks for Alternatives.md. Run from the project root after sourcing environment.sh."""
import csv
import math
from pathlib import Path
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
ENG = ROOT / "design/engineering"
sys.path[:0] = [str(ROOT / "src"), str(ENG / "drive")]
import dynamics as d

M, R = d.c.dry, d.c.bays["sound", 5]
A = 2.5 * d.USABLE * d.PAD_AREA
RADIUS = math.sqrt(A/math.pi)
GROSS = RADIUS/math.sqrt(d.USABLE)
FITTED = d.PADS
ARMS = np.array([[3500*s, 700*s-2200*k, 700*s+2200*k]
                 for s in (-1., 1.) for k in (-1., 1.)])
J0 = np.diag(d.c.I)
J1 = .95*J0 + .05*M/4 * (np.eye(3)*np.sum(ARMS**2) - ARMS.T@ARMS)
with (ENG / "drive/sizing.csv").open() as stream:
    limits = {r["quantity"]: float(r["value"]) for r in csv.DictReader(stream)}
with (ENG / "results.csv").open() as stream:
    ledger = {r["key"]: float(r["value"]) for r in csv.DictReader(stream)}


def request(t, pads, inertia):
    x = d.Motion(t)
    x.T = d.attitude(t)[2]@inertia + np.cross(x.w, x.w@inertia)
    correction = np.einsum("nj,ijk->nik", x.T, d.pad_map(pads))
    return x, correction


def candidate(t0, dt, pads, inertia):
    t = t0 + dt*(.5 + np.arange(round((307-t0)/dt)))
    x, correction = request(t, pads, inertia)
    mass = np.full(len(t), M+R)
    for _ in range(8):
        f = mass[:, None, None]*x.F[:, None, :]/(4*M) + correction
        total = d.norm(f).sum(axis=1)
        share = total/total.sum()
        prev, mass = mass, M + R*(1 - np.cumsum(share) + share/2)
    assert abs(prev-mass).max() < .01
    assert abs(f.sum(axis=1)-mass[:, None]*x.F/M).max() < 1.
    assert abs(np.cross(pads, f).sum(axis=1)-x.T).max() < 12.
    u = total.sum()*dt/R
    expense = .5*R*u*u/.99/1e15
    print(f"From {t0:.2f}, dt={dt:g} s    speed {u:.5f} m/s    {expense:.6f} PJ"
          f"    {total.max()*u/2/.99/1e15:.5f} PW    {d.norm(f).max()/A/1e6:.5f} MPa")
    assert 23000 < u < 24000 and expense < 480.

    def at(q):
        z, extra = request(q, pads, inertia)
        m = np.interp(q, np.r_[t0, t, 307.], np.r_[M+R, mass, M])
        return z, extra + m[:, None, None]*z.F[:, None, :]/(4*M)

    # One-sided directions of nonzero thrust. The sample straddles each knot.
    edges = np.array([k for k in d.KNOTS if t0 < k < 307.])
    a, b = [at(edges+epsilon)[1] for epsilon in (-1e-8, 1e-8)]
    jump = np.rad2deg(np.arccos(np.clip(d.dot(a, b)/d.norm(a)/d.norm(b), -1., 1.)))
    end, jets = at(np.array([307.]))
    flow = d.norm(jets).sum()/u
    print(f"  Last input {flow*u*u/2/.99/1e15:.5f} PW    load {d.norm(jets).max()/A/1e6:.5f} MPa")
    print("  Peak jumps (deg)", dict(zip(edges.tolist(), jump.max(axis=1).round(4).tolist())))
    print(f"  Last flow {flow/1000:.2f} t/s. Remaining 48 t last {48000/flow*1e3:.5f} ms")
    if pads is FITTED:
        t_e = np.array([296.55, 304.65])
        y, jets = at(t_e)
        n = jets[:, 3]/d.norm(jets[:, 3])[:, None]
        n = np.einsum("ni,nij->nj", n, y.B)
        p = y.p + np.einsum("i,nij->nj", pads[3], y.B)
        v = np.einsum("ni,nij->nj", y.v, y.B) - u*n
        elapsed = np.full(len(t_e), .23)
        for _ in range(6):
            arr = t_e + elapsed
            q = d.path(arr)[0] + np.einsum("i,nij->nj", pads[1], d.attitude(arr)[0])
            offset = q-p-elapsed[:, None]*v
            elapsed -= d.dot(offset, n)/u
        assert abs(d.dot(offset, n)).max() < 1e-6 and np.all(d.norm(offset) < RADIUS)
        print("  Hit times", arr, "required launch radii (m)", d.norm(offset))
        # The smaller 51,840 m² case also has a witness, even though the
        # centre hit above lies outside its active disk. Aim off centre.
        elapsed = np.full(len(t_e), .23)
        for _ in range(8):
            arr = t_e + elapsed
            z, rear = at(arr)
            w = np.einsum("ni,nij->nj", rear[:, 1]/d.norm(rear[:, 1])[:, None], z.B)
            q = z.p + np.einsum("i,nij->nj", pads[1], z.B)
            delta = q-p-elapsed[:, None]*v
            aim = -.5*(delta-d.dot(delta, w)[:, None]*w)
            offset = delta + aim
            elapsed -= d.dot(offset, n)/u
        assert max(abs(d.dot(offset, n)).max(), abs(d.dot(aim, w)).max()) < 1e-6
        assert max(d.norm(offset).max(), d.norm(aim).max()) < RADIUS/math.sqrt(2.5)
        print("  Off-centre hits", arr, "launch radii (m)", d.norm(offset), "target radii (m)", d.norm(aim))
        assert abs(expense - 473.560616) < .001
    else:
        print(f"  Uniform angular ring cap {math.degrees(math.acos(math.sqrt(expense/480))):.4f} deg")
        # Four independent direct supports. Minimum mass at a specified
        # allowable axial stress/density, ignoring the inertia of the links.
        alpha = d.attitude(end.t)[2]
        acceleration = end.F/M + np.cross(alpha, pads) + np.cross(end.w, np.cross(end.w, pads))
        transfer = jets[0] - (.05*M/4)*acceleration
        half = np.array([d.c.length, d.c.height, d.c.width])/2
        lengths = d.norm(np.maximum(0., np.abs(pads)-half))
        demand = d.norm(transfer)@lengths
        print("  Support spans (m)", lengths.round(2), "loads (GN)", (d.norm(transfer)/1e9).round(2))
        print(f"  Force × length {demand/1e15:.5f} PN m    if all of 02 {demand/d.c.bays['sound', 2]/1e6:.4f} MJ/kg")
    return expense


def clearance(t0, t1, dt):
    # All possible remaining centred feed masses. The test uses a direction
    # cone about each midpoint and no angular acceleration across a knot.
    pads = ARMS
    rho = d.norm(pads).max()
    box = np.array([d.c.length, d.c.height, d.c.width])/2
    rho = max(rho, d.norm(box))
    amax = max(d.norm(d.A0), d.norm(d.A1))
    w, alpha, beta = [limits[k]*1.000001 for k in ("bound_w", "bound_alpha", "bound_beta")]
    dT = np.linalg.norm(J1, 2)*(beta+3*w*alpha)
    da = d.norm(d.A1-d.A0)/28 + w*amax
    tau = .50
    assert 23000*tau > 2*(rho+GROSS) + .5*amax*tau*tau and amax*34 < 23000
    assert all(abs((k-t0)/dt-round((k-t0)/dt)) < 1e-7 for k in d.KNOTS if t0 < k <= t1)
    t = t0 + dt*(.5+np.arange(round((t1-t0)/dt)))
    x, trim = request(t, pads, J1)
    a = x.F/M
    f = trim + (M+R/2)*a[:, None, :]/4
    pair, shell, peak = math.inf, math.inf, 0.
    for j, operator in enumerate(d.pad_map(pads)):
        mag = d.norm(f[:, j])
        n = f[:, j]/mag[:, None]
        delta = dt/2*(dT*np.linalg.norm(operator, 2)+(M+R)*da/4*(t0 >= 279))
        low = mag - R*d.norm(a)/8 - delta
        peak = max(peak, np.max(mag+R*d.norm(a)/8+delta))
        assert low.min() > 0
        angle = (R*d.norm(np.cross(a, n))/8+delta)/low
        # The source need not aim through its own centre. Enclose the face
        # in a sphere, then allow target motion and error at all flight times.
        margin = GROSS + 24000*tau*angle + w*rho*tau + .5*amax*tau**2
        for k, other in enumerate(pads):
            if j == k:
                continue
            h = pads[j] - other
            near = h-np.maximum(0, n@h)[:, None]*n
            pair = min(pair, (d.norm(near)-margin-GROSS).min())
        # Enlarging every half-width by margin encloses the Euclidean tube.
        # Separation along one coordinate suffices at every ray parameter.
        def misses(extra):
            extent = box+margin[:, None]+extra
            lo = (pads[j]-extent)/n
            hi = (pads[j]+extent)/n
            return np.all(np.maximum(np.minimum(lo, hi).max(axis=1), 0.) >
                          np.maximum(lo, hi).min(axis=1))
        shell = min(shell, next(e for e in (500, 250, 100, 50, 10, 0) if misses(e)))
    print(f"  {t0:g}–{t1:g} s    clear of other disks by {pair:.2f} m    box by ≥ {shell:g} m")
    print(f"  Pressure ≤ {peak/A/1e6:.4f} MPa    input ≤ {4*peak*24000/2/.99/1e15:.4f} PW")
    assert pair > 0 and shell > 0 and peak < A*5e6 and 4*peak*24000/2/.99 < 60e15


def counterloads():
    # Equal reaction mass per occupied axis, split symmetrically across it.
    mass = 1.5e12
    impulse = ledger["ark_impulse"]
    v = impulse/mass
    cost = impulse*v/2/.9965/1e15
    rate = ledger["ark_force"]*v/.9965/1000
    paths = [d.c.ark(332, j)[0]-d.c.ark(318, j)[0]-208*14 for j in range(3)]
    runout = np.array(paths)*M/mass
    # Each symmetric pair has the same transverse centre as its passenger.
    axes = np.array(d.c.ARKS)[:, 1:]-np.array(d.c.GATE)[1:]
    weights = np.stack([axes + [0., offset] for offset in (-30000., 30000.)])
    assert np.allclose(weights.mean(axis=0), axes)
    assert d.norm(weights).min() > 22000
    # Axial distance between each passenger and its paired masses increases
    # monotonically as a signed difference. Check both absolute extrema.
    spans = [math.hypot(30000., d.c.ark(t, j)[0]-d.c.GATE[0]+(runout[j] if t == 332 else 0.))
             for j in range(3) for t in (318, 332)]
    assert max(spans) < 36000
    print(f"  Maximum distance to opposite load {max(spans):.2f} m")
    assert np.isclose(impulse, M*(d.c.ark(332, 0)[1]-208))
    assert abs(v-123.52) < .001 and abs(runout.max()-663.04) < .001
    print("Counterloads", runout, "m", v, "m/s", cost, "PJ", rate, "PW")
    print("Station", ledger["gate_cost"]+cost, ledger["system_rate"]+rate,
          ledger["gate_heat"]+.0035*cost)
    assert ledger["gate_cost"]+cost < 440 and ledger["system_rate"]+rate < 80
    assert ledger["gate_heat"]+.0035*cost < ledger["gate_sink"]
    brake = M*(4068-1597)
    print("Receiving recoil", brake/mass, "m/s", brake**2/(2*mass*1e15),
          "PJ", brake**2/(6.5*mass*1e15), "PW")


def ion():
    with (ENG / "propulsion/numbers.csv").open() as stream:
        n = {r["key"]: float(r["value"]) for r in csv.DictReader(stream)}
    power = n["peak_N"]/(40e-6)
    grid = n["peak_N"]/(n["beam_density_N_m2"]*d.USABLE*n["active_five_m2"])
    print("Ion peak power multiple", power/d.c.rated, "grid multiple", grid)
    for current, speed in [(1, 1), (20, 1), (1, 20), (20, 20)]:
        u = 3401*d.c.g*speed
        mass = M*math.expm1(n["integral_dv"]/u)
        energy = .5*mass*u*u/n["ideal_ion_efficiency"]
        print(f"  {current}× current, {speed}× speed. Nominal installed grid footprint ×{grid/current/speed:.2f}"
              f"    {energy/1e15:.2f} PJ   {power*speed/1e15:.3f} PW")
    with (ROOT / "design/log/designs.csv").open() as stream:
        periods = list(csv.DictReader(stream))
    start = periods[0]
    assert int(start["year"]) == 2026 and len(periods) == 29
    watts_per_kg = 1000*float(start["electricMW"])/float(start["tonnes"])
    scale = power/M/watts_per_kg
    print("Plant endpoint multiple", scale, "doubling intervals (y)", 274/math.log2(grid), 274/math.log2(scale))
    for period in (10, 12, 13, 15):
        def first(target):
            return next((r["year"] for r in periods if 2**((int(r["year"])-2026)/period) >= target), "later")
        print(f"  Doubling in {period} years    grid {first(grid)}    continuous plant {first(scale)}")


if __name__ == "__main__":
    for start, centres, J in [(279., FITTED, J0), (273.98, ARMS, J1)]:
        e = [candidate(start, h, centres, J) for h in (.01, .005)]
        assert abs(e[0]-e[1]) < .0001
    clearance(273.98, 279., .0005)
    clearance(279., 307., .005)
    counterloads()
    ion()
