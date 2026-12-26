#!/usr/bin/env python3
"""TARE pre-release audit. Run directly to write feed.csv, or with --check.

This is a geometric and mechanical design test in the parent frame, in SI.
It is not a simulation of a physical field generator. No external packages.
"""
from __future__ import annotations

import argparse
import csv
import io
import math
import struct
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ETA = .9965
TIP = .12
TIP_ALLOWANCE = 2.0  # m per coordinate, derived in Feed.md
FRAME = 1.5         # m, upper bound on combined inward encroachment by any one lining feature
TOL = .10           # m per body per coordinate, trial combined position and construction budget
CLOCK = .00004      # s per release, also used to cover precision of the scene clock


def require(test, why):
    if not test:
        raise ValueError(why)


def table(name, delimiter=","):
    with (ROOT / name).open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream, delimiter=delimiter))


def f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def smooth(x):
    q = max(0., min(1., x))
    return q**3 * (10 - 15*q + 6*q*q)


def integral(x):
    """Integral of 3q² − 2q³, confined to the active portion."""
    return x**3 - .5*x**4


@dataclass(frozen=True)
class Feed:
    craft: str
    parent: str
    tick: float
    first: float
    ports: int                    # active ports per parent
    cuts: int                     # galleries on each parent
    pitch: tuple[float, float, float]  # u, v, s (transverse, vertical, axial)
    columns: int
    rows: int                     # rows in the transverse plane
    speed: float
    handoff: float                # beginning of the fixed accelerator
    merge: float
    aligned: float
    release: float
    cap: float
    neck: float
    face: float
    lip: float
    inboard: tuple[float, float]  # clear half spans before lining hardware
    outlet: tuple[float, float]

    @property
    def blue(self):
        return self.craft == "needle"


BLUE = Feed("needle", "sound", .002985, 117.49, 24, 24, (29., 12., 43.), 4, 5,
            900., 690., 850., 1102., 1251., 68., 700., 1140., 1166.5, (73., 47.), (51., 22.5))
RED = Feed("razor", "judge", .0024, 129., 16, 32, (36., 40., 36.), 4, 2,
           628., 1170., 1440., 1710., 1879., 496., 1465., 1760., 1779., (79., 71.), (27., 29.))


def crosscheck():
    """Refuse stale numbers if the compared scene inputs have been altered."""
    expectations = {
        "src/gallery.inl": (
            ".073f,.047f,.051f,.0225f,.068f,.700f,1.140f",
            ".079f,.071f,.027f,.029f,.496f,1.465f,1.760f",
            "blue?1.1665f:1.779f", "s*(width-.00058f)", "V(.00093,.003,.005)",
            "0,.00076f,IRON", "q.wo-.00031f", "V(.00065,.00088,.02)",
        ),
        "src/sortie.hpp": (
            "117.49f+.002985f*n", "129.f+.0024f*n", "b.slot=n%24",
            "b.parent=n%4;b.slot=(n/4)%16", "blue?(n/24)%20:(n/64)%8",
            "29.f*((i%4)-1.5f),12.f*((i/4)-2)", "40.f*((i/4)-.5f),36.f*((i%4)-1.5f)",
            "lin(850,1102,u):lin(1440,1710,u)", "blue?1251.f:1879.f",
            "blue?900.f:628.f", ".5f*a*sq(age)*cube(q)*(10.f-15.f*q+6.f*q*q)",
            "V(.087f,.036f*up,.092f*flank)", "V(.084f,.123f*up,0)", "116.26f+.040f*slot", "127.3f+.052f*slot",
            "-2.302f+.278854f*index,-.074872f,flank*1.251f", "1.879f,up*(.823f+.199f*i),.082f*flank",
        ),
        "src/core.hpp": (".038,.009,.026", ".03,.032,.015", ".19,.036,.013"),
        "src/blocking.inl": (
            "lin(-.12f,0.f,age)", "age*cube(a)*(10.f-15.f*a+6.f*a*a)",
            "orient(release*b.tangent(h))*rx(release[1].z+.046f*h)",
            "-3.5f+2.3f*sinf(time*.029f)", "1.4f*sinf(.022f*time)", ".83f+1.61f*sinf(.014f*time)",
            ".053f+.11f*j-.28f*ramp(60,89,time)+.11f*sinf(1.13f*j+.061f*time)",
            "V(-1,-.164,.26)", ".067f*s", ".018f+.048f*on", "136.84f,1.23f",
        ),
    }
    for file, tokens in expectations.items():
        text = "".join((ROOT / file).read_text(encoding="utf-8").split())
        for token in tokens:
            require(token in text, f"Review {file} for changes to {token}")
    for item, row in zip((BLUE, RED), table("design/review/Launch.csv")):
        require(item.speed*(item.tick*int(row["banks"])-2*CLOCK) < float(row["lane_distance_m"]),
                "Repeat interval precision changed")
        require(int(row["overlap_pairs"]) == 0, "Revisit the exterior handoff")


def alignment(f, t, n):
    """In-plane roll of the rigid body at handoff, measured in the parent frame.

    Uses the pre-turn attitudes in blocking.inl, orient() from core.hpp,
    and world-space roll release[1].z. q is the extra applied camera-world
    roll. Only the absolute sine and cosine affect the projected box extent.
    """
    if f.blue:
        p = math.radians(1.4*math.sin(.022*t))
        y = math.radians(.83+1.61*math.sin(.014*t))
        b = math.radians(-3.5+2.3*math.sin(.029*t))
        q = math.sin(y)*math.sin(p)*math.cos(b) + math.cos(y)*math.sin(b)
        return math.atan2(math.sin(p), math.cos(p)*math.cos(b)) - (1 if n%2 else -1)*q
    parent = n % 4
    b = .053+.11*parent-.28+.11*math.sin(1.13*parent+.061*t)
    # Court points along d. w = unit(d × Y), up = w × unit(d).
    wz = -1/math.hypot(1., .26)
    uz = -.26*wz*.164/math.sqrt(1+.164**2+.26**2)
    q = uz*math.cos(b) + wz*math.sin(b)
    return q-b


def tip_extrema():
    # Terminal displacement in s², before multiplication by the scripted
    # post-release acceleration, is TIP² g(x), g(x) = (1-x)² S(x)/2.
    def dg(x):
        return x*x*(15+x*(-70+x*(115+x*(-81+21*x))))
    def ddg(x):
        return x*(30+x*(-210+x*(460+x*(-405+126*x))))

    # d³g/dx³ = 30(1−x)²(21x²−12x+1). Bisect in the monotone branches.
    a, b = [(6+k*math.sqrt(15))/21 for k in (-1, 1)]
    def root(lo, hi):
        key = ddg(lo)
        require(key*ddg(hi) < 0, "Tip acceleration bracket")
        for _ in range(60):
            x = (lo+hi)*.5
            if key*ddg(x) > 0:
                lo = x
            else:
                hi = x
        return (lo+hi)*.5

    f0, f1 = [TIP*dg(x) for x in (root(a, b), root(b, 1.))]
    require(f0 > 0 > f1, "Tip velocity extrema")
    return f0, f1, max(abs(ddg(x)) for x in (a, b, 1.))


def audit(f, ships, bays):
    out = []
    def save(key, value, unit):
        out.append((f.craft, key, format(value, ".12g"), unit))
        return value

    ship = ships[f.craft]
    home = ships[f.parent]
    parents = int(home["units"])
    total = int(ship["units"])
    mass = 1000*float(ship["tonnes"])
    a, b, c = (.5*float(ship[col]) for col in ("beam", "height", "length"))
    slots = f.ports*parents
    repeat = f.tick*slots
    per_port = math.ceil(total/slots)
    channels = f.rows*f.columns
    max_rows = math.ceil(per_port/channels)
    du, dv, ds = f.pitch
    umax = du*(f.columns-1)/2
    vmax = dv*(f.rows-1)/2
    radius = math.hypot(umax, vmax)
    H = (f.release-f.merge)/f.speed
    Tm = (f.aligned-f.merge)/f.speed
    v0 = ds/(channels*repeat)
    Ta = 2*(f.merge-f.handoff)/(v0+f.speed)
    Ts = 2*9/v0
    wait = Ts+Ta+H
    z0 = f.handoff-9
    zlast = z0-(max_rows-1)*ds
    period = channels*repeat

    def ramp(x):
        return f.handoff+Ta*(v0*x+(f.speed-v0)*integral(x))

    def at(t, j):
        """Axial position, t relative to release of this body's center, j starts at 0."""
        x = (t+wait+j*period)/Ts
        if x <= 0:
            return z0-j*ds
        if x < 1:
            return z0-j*ds + v0*Ts*integral(x)
        if t < -H-Ta:
            return f.handoff+v0*(t+H+Ta)
        if t < -H:
            return ramp((t+H+Ta)/Ta)
        return f.release+f.speed*t

    def check_at(t, j, value):
        require(abs(at(t, j)-value) < 1e-8, "Feed path discontinuity")

    save("vehicles", total, "per fleet")
    save("parents", parents, "per fleet")
    save("open_mouths", f.ports, "per parent")
    save("cuts", f.cuts, "per parent")
    save("columns", channels, "per mouth")
    save("longest_column", max_rows, "vehicles")
    save("repeat", repeat, "s")
    save("slot_spacing", repeat*f.speed, "m")
    save("stack_speed", v0, "m/s")
    save("stack_t", Ts, "s")
    save("acceleration_t", Ta, "s")
    save("merge_t", Tm, "s")
    save("straight_t", H-Tm, "s")
    save("first_move", f.first-wait, "s")
    save("first_release", f.first, "s")
    save("last_release", f.first+(total-1)*f.tick, "s")
    save("deepest_center", zlast, "m")
    save("leading_center", z0, "m")
    save("cap_gap", zlast-c-f.cap-TOL, "m")

    # Starting from rest in a single mouth fails for a long throw. A constant
    # acceleration estimate is a counterexample, not a universal force limit.
    a1 = f.speed**2/2000
    save("single_1km_throw_acceleration", a1, "m/s²")
    save("single_1km_first_displacement", .5*a1*repeat**2, "m")
    save("single_1km_min_starts", math.ceil(math.sqrt(4*c/a1)/repeat), "parallel starts")
    save("single_start_max_throw", (f.speed*repeat)**2/(8*c), "m")
    require(.5*a1*repeat**2 < 2*c, "Single-file counterexample no longer holds")

    for j in range(max_rows):
        check_at(-wait-j*period, j, z0-j*ds)
        check_at(-Ta-H-j*period, j, f.handoff-j*ds)
        check_at(-Ta-H, j, f.handoff)
        check_at(-H, j, f.merge)
        check_at(-H+Tm, j, f.aligned)
        check_at(0, j, f.release)

    max_u = max_v = error = 0.
    ready = math.inf
    last = 0.
    energies = []
    used = {}
    for n in range(total):
        t = f.first+n*f.tick
        scene = f32(f32(f.first)+f32(f32(f.tick)*n))
        error = max(error, abs(scene-t))
        last = max(last, scene)
        slot = n%24 if f.blue else (n//4)%16
        ready = min(ready, scene-((116.26+.040*slot) if f.blue else (127.3+.052*slot)))
        roll = alignment(f, scene, n)
        si, co = abs(math.sin(roll)), abs(math.cos(roll))
        max_u = max(max_u, a*co+b*si)
        max_v = max(max_v, b*co+a*si)
        i = (n//slots) % channels
        u = du*((i%f.columns)-(f.columns-1)/2)
        v = dv*((i//f.columns)-(f.rows-1)/2)
        e = .5*mass*(1.875/Tm)**2*(u*u+v*v)
        energies.append(e)
        k = (n%slots, i)
        used[k] = used.get(k, 0)+1

    require(len(used) == channels*slots and max(used.values()) == max_rows, "Occupancy changed")
    require(error < CLOCK, "Single precision clock exceeds allowance")
    save("clock_mismatch", error*1e6, "µs")
    save("shortest_column", min(used.values()), "vehicles")
    save("max_transverse_span", 2*max_u, "m")
    save("max_vertical_span", 2*max_v, "m")
    clear_u = save("column_gap_u", du-2*(max_u+TOL), "m")
    clear_v = save("column_gap_v", dv-2*(max_v+TOL), "m")
    clear_s = save("column_gap_s", ds-2*(c+TOL), "m")
    require(min(clear_u, clear_v, clear_s) > 0, "Overlapping held vehicles")
    require(zlast-c-f.cap > TOL, "Back wall collision")

    # Before merging, columns separate crossways. Within a column, the entire
    # stack translates together, then each leading body only gets faster.
    # From merge onward, even a neighbor in another column cannot catch up.
    delay = repeat-2*CLOCK
    require(Ta > delay and H > TIP+delay, "Check velocity history intervals")
    separation = f.merge-ramp(1-delay/Ta)
    save("first_merged_separation", separation, "m")
    gap = save("merge_axial_gap", separation-2*(c+TOL+TIP_ALLOWANCE), "m")
    sphere = math.sqrt(a*a+b*b+c*c)
    release_gap = save("handoff_sphere_gap", f.speed*delay-2*(sphere+TOL), "m")
    require(min(gap, release_gap) > 0, "Catch-up during merge or at release")
    require(H-Tm > TIP, "Tip must start with no transverse motion")
    axial = 0. if f.blue else 87.
    side = math.hypot(84, 123) if f.blue else math.hypot(36, 92)
    accel_tip = math.hypot(axial, side)
    # Max 0.28 rad/s of relative rotation per second of virtual flight.
    tip_excursion = sphere*.28*TIP + .5*TIP*TIP*accel_tip
    require(tip_excursion < TIP_ALLOWANCE, "Tip envelope too small")
    save("tip_envelope", tip_excursion, "m")
    f0, f1, max_ddg = tip_extrema()
    def tip_gain(d):
        return d*f.speed*axial + .5*(d*accel_tip)**2
    # Blue has a rest in between two positive excursions in transverse
    # kinetic energy. Red energy is monotone in d as the base speed is axial.
    require(f.blue or f.speed*axial+f1*accel_tip**2 > 0, "Tip work stationary point")
    E_tip = mass*total*(tip_gain(f0)+abs(tip_gain(f1)))
    save("tip_energy_each_way", E_tip/1e12, "TJ per fleet")
    save("tip_acceleration", max_ddg*accel_tip, "m/s²")

    # Continuous lower bound for each edge. In one interval the wall can only
    # narrow while the absolute center offset can only decrease. Take the worst
    # of each independently, the forward corner for s, plus hardware and error.
    N = 2000
    def wall(axis, s):
        x = max(0., min(1., (s-f.neck)/(f.face-f.neck)))
        return f.inboard[axis]*(1-x)+f.outlet[axis]*x
    for axis, name, off, dim in ((0, "u", umax, max_u), (1, "v", vmax, max_v)):
        end = f.merge+c+TOL
        residual = wall(axis, end)-off-dim-TOL-FRAME
        for j in range(N):
            front = end+(f.aligned-f.merge)*(j+1)/N
            offset = off*(1-smooth(j/N))
            residual = min(residual, wall(axis, front)-offset-dim-TOL-FRAME)
        tipped = f.outlet[axis]-dim-TOL-FRAME-TIP_ALLOWANCE
        save("wall_gap_"+name, min(residual, tipped), "m")
        require(min(residual, tipped) > 0, "Wall or rail collision")
    spacing = 278.854 if f.blue else 199.
    between = spacing-2*f.inboard[0 if f.blue else 1]
    if not f.blue:
        between = min(between, 164-2*f.inboard[0])
    save("adjacent_raw_cut_gap", between, "m")
    require(between > 0, "Neighboring gallery cuts overlap")
    save("minimum_ready", ready, "s")
    speed = math.hypot(f.speed, 1.875*radius/Tm)
    acc = 1.5*(f.speed-v0)/Ta
    side_acc = 10/math.sqrt(3)*radius/Tm**2
    if f.blue:
        front_time = (67+6.5+c+TIP_ALLOWANCE+TOL)/f.speed
        tail_time = (67-6.5-c-TIP_ALLOWANCE-TOL)/f.speed
        save("open_gap_v", 48-max_v-TIP_ALLOWANCE-TOL, "m")
        save("door_entry_margin", ready-front_time-CLOCK, "s")
        save("door_exit_margin", 136.84-last+tail_time-CLOCK, "s")
        # Collective slowed time until a full stop. All relative positions
        # replay a prefix of the same trajectory. A late closure is excluded.
        stop = .44
        free = (ready-front_time-2*CLOCK-.010-.5*stop)*f.speed
        save("conditional_stop_gap", free, "m")
        save("conditional_stop_acceleration", max(acc,side_acc)+1.5*speed/stop, "m/s²")
        require(free > 0 and last-tail_time < 136.84, "Insufficient opening interval")

    # The ramp and merge do not overlap. Axial kinetic work includes the
    # initial 9 m, already counted in the parent launch budget.
    E_main = .5*mass*total*f.speed**2
    E_merge = math.fsum(energies)
    save("release_energy", E_main/1e12, "TJ per fleet")
    save("merge_energy_each_way", E_merge/1e12, "TJ per fleet")
    save("merge_plus_tip_each_way", (E_merge+E_tip)/1e12, "TJ per fleet")
    save("merge_plus_tip_heat", (E_merge+E_tip)*(1/ETA-ETA)/1e9, "GJ per fleet")
    save("merge_heat", E_merge*(1/ETA-ETA)/1e9, "GJ per fleet")
    save("merge_heat_without_recovery", E_merge/ETA/1e12, "TJ per fleet")
    save("peak_side_speed", 1.875*radius/Tm, "m/s")
    save("peak_axial_acceleration", acc, "m/s²")
    save("peak_side_acceleration", side_acc, "m/s²")
    save("peak_load", max(acc, side_acc)*mass/1e6, "MN")
    save("peak_guide_impulse", mass*1.875*radius/Tm/1e6, "MN s")
    save("peak_speed", speed, "m/s")

    # A conservative sum of noncoincident per-stage maxima. The moving
    # stack has at most max_rows bodies per concurrently starting column.
    def simultaneous(duration):
        return math.ceil((duration+2*CLOCK)/(f.tick*parents))
    p0 = mass*v0*(1.5*v0/Ts)*simultaneous(Ts)*max_rows
    p1 = mass*f.speed*acc*simultaneous(Ta)
    p2 = mass*(1.875*radius/Tm)*side_acc*simultaneous(Tm)
    p3 = mass*(f.speed+accel_tip*max(f0, -f1))*max_ddg*accel_tip*simultaneous(TIP)
    save("parent_positive_power_bound", (p0+p1+p2+p3)/ETA/1e12, "TW")
    save("axial_concurrent_cap", simultaneous(Ta), "per parent")
    save("merge_concurrent_cap", simultaneous(Tm), "per parent")

    # If a literal static acceleration gradient acted pointwise rather than
    # tracking the whole hull, one end would enter while the other was coasting.
    low, high = 0., 1.
    for _ in range(60):
        x = .5*(low+high)
        if ramp(x) < f.handoff+c:
            low = x
        else:
            high = x
    save("bare_gradient_delta_at_entry", 6*x*(1-x)*(f.speed-v0)/Ta, "m/s²")

    # Rectangular accounting volumes. A cavity may cut empty space outside
    # the rendered solids. No claim of a measured interior or usable fill.
    cut_area = 4*math.prod(f.inboard)
    full_width = cut_area*(f.neck-f.cap)
    dw, dh = (hi-lo for hi,lo in zip(f.outlet, f.inboard))
    w,h = f.inboard
    taper = 4*(f.face-f.neck)*(w*h+(w*dh+h*dw)/2+dw*dh/3)
    through = 4*math.prod(f.outlet)*(f.lip-f.face)
    nominal = [math.prod(float(row[k]) for k in ("dx_m","dy_m","dz_m")) for row in bays
               if row["hull"] == f.parent and row["id"] in ("13","15")]
    require(len(nominal) == 2, "Missing flight allocation")
    cold = f.ports*channels*max_rows*du*dv*ds
    active = f.ports*(full_width+taper+through)
    all_cuts = f.cuts*(full_width+taper+through)
    home_box = math.prod(float(home[k]) for k in ("length","beam","height"))
    save("vehicle_boxes", (total/parents)*8*a*b*c/1e6, "million m³ per parent")
    save("cold_pitch_boxes", cold/1e6, "million m³ per parent")
    save("room13_schematic", nominal[0]/1e6, "million m³ per parent")
    save("rooms13_15_schematic", sum(nominal)/1e6, "million m³ per parent")
    save("active_galleries", active/1e6, "million m³ per parent")
    save("all_galleries", all_cuts/1e6, "million m³ per parent")
    save("all_cut_box_fraction", 100*all_cuts/home_box, "%")
    require(2*umax+2*max_u+2*TOL <= f.columns*du and 2*vmax+2*max_v+2*TOL <= f.rows*dv,
            "Cold pitch estimate lost validity")
    return out


def generate():
    crosscheck()
    ships = {x["key"]: x for x in table("design/ships.psv", "|")}
    bays = table("design/plans/bays.csv")
    stream = io.StringIO()
    writer = csv.writer(stream, lineterminator="\n")
    writer.writerow(("craft", "measure", "value", "unit"))
    for f in (BLUE, RED):
        writer.writerows(audit(f, ships, bays))
    return stream.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare with the repository table")
    args = parser.parse_args()
    text = generate()
    path = HERE / "feed.csv"
    if args.check:
        require(path.read_text(encoding="utf-8") == text, "Review and regenerate feed.csv")
    else:
        path.write_text(text, encoding="utf-8")
    print(f"Validated both departure feeds and {text.count(chr(10))-1} values.")


if __name__ == "__main__":
    main()
