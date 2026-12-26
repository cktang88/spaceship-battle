#!/usr/bin/env python3
"""Reproduce TARE's engineering exhibits from the published measurements.

Run from the project root with Python 3.10+ and no additional packages.
python3 src/constraints.py --check    # verify the published answers
python3 src/constraints.py            # regenerate the derived CSV files
See design/engineering/README.md for assumptions and for updating the C++ probe.
All internal units are SI, except the few explicitly marked km quantities.
"""
from __future__ import annotations

import argparse
import csv
import io
import json
from math import acos, asin, ceil, cos, degrees, exp, hypot, pi, radians, sin, sqrt, tan
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "design/engineering"


def read(name):
    with (ROOT / name).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="|" if name.endswith(".psv") else ","))


def probe(name):
    return read("design/engineering/" + name + ".csv")


def nice(x):
    return format(x, ".11g") if isinstance(x, float) else x


files = {}
metrics = {}
results = [["case", "quantity", "value", "unit", "key"]]
tests = [["case", "proposal", "result", "unit", "allowance", "fits", "qualification"]]
verification = []


def record(case, name, key, val, unit):
    assert key not in metrics, key
    metrics[key] = val
    results.append([case, name, val, unit, key])
    return val


def trial(case, name, observed, unit, allowed, why):
    tests.append([case, name, observed, unit, allowed, "yes" if observed <= allowed else "no", why])


def check(condition, statement):
    if not condition:
        raise ArithmeticError(statement)
    verification.append(statement)


def output(name, rows):
    stream = io.StringIO()
    writer = csv.writer(stream, lineterminator="\n")
    for line in rows:
        writer.writerow([nice(x) for x in line])
    files[name + ".csv"] = stream.getvalue()


def add(a, b):
    return tuple(i+j for i, j in zip(a, b))


def sub(a, b):
    return tuple(i-j for i, j in zip(a, b))


def mul(k, v):
    return tuple(k*x for x in v)


def dot(a, b):
    return sum(i*j for i, j in zip(a, b))


def norm(v):
    return sqrt(dot(v, v))


def cross(a, b):
    x, y, z = a
    u, v, w = b
    return y*w-z*v, z*u-x*w, x*v-y*u


def unit(v):
    return mul(1/norm(v), v)


def combination(*items):
    return tuple(sum(a*x[i] for a, x in items) for i in range(3))


def ramp(a, b, t):
    q = min(1, max(0, (t-a)/(b-a)))
    return q*q*(3-2*q), 6*q*(1-q)/(b-a), (6-12*q)/(b-a)**2 if 0 < q < 1 else 0


ships = {r["key"]: r for r in read("design/ships.psv")}
mass = {k: float(r["tonnes"])*1000 for k, r in ships.items()}
count = {k: int(r["units"]) for k, r in ships.items()}
bays = {(r["hull"], int(r["id"])): float(r["tonnes"])*1000 for r in read("design/plans/bays.csv")}
epoch = next(r for r in read("design/log/designs.csv") if int(r["year"]) == 2300)
dimensions = {r["measurement"]: float(r["value"]) for r in probe("clearance")}
dry = mass["sound"] - count["needle"]*mass["needle"] - count["pod"]*mass["pod"]
length, width, height = (float(ships["sound"][k]) for k in ("length", "beam", "height"))
# Temperature rise allowance and active fraction are story assumptions.
cp, delta_T, active = 140., 500., .75
bank = {k: bays[k, 9]*cp*delta_T*active for k in ships if (k, 9) in bays}
c, G, solar_mass, g, sigma = 299792458., 6.67430e-11, 1.98847e30, 9.80665, 5.670374419e-8
MW, GW, TW, PW, GJ, TJ, PJ, Mt = 1e6, 1e9, 1e12, 1e15, 1e9, 1e12, 1e15, 1e9
rated, idle = float(epoch["electricMW"])*MW, float(epoch["idleWasteMW"])*MW
temp, epsilon = float(epoch["hotK"]), .88
flux = epsilon*sigma*(temp**4-3**4)
store = 24*PJ
loss = .0035
charge_eta = .93
plant_eta = .93
charge_power = 100*GW
charge_time = 72*3600.
baseline = 180*GW
external_heat = 6*GW
field_power = 6*60*GW
field_heat = field_power*(.25+1/plant_eta-1)
shield_start, shield_end = 109.30, 266.
CARRIER_PEAK = 3*PW
GATE_PEAK = 80*PW
GATE_STORE = 440*PJ
MOUTH = (27000., -7800., 200.)
GATE = (38000., 1000., -4000.)
COLD = unit((.423, -.834, -.362))
# The orbital fixture is chosen for the story. See the notes on frame matching.
pole = unit((.182, .976, -.12))
sun = unit((-.38, .90, -.18))  # Rán. The Sirius arrival uses its own star.
radius = 60000e3
centre = mul(2.49*radius, unit((-.185, -.373, -.906)))
R = norm(centre)
r0 = mul(-1, centre)
omega = mul(.000142, pole)
V0 = cross(omega, r0)
n = norm(V0)/R
mu = n*n*R**3
planet_mass = mu/G
planet_I = .4*planet_mass*radius**2
tidal = 2*mu/(R-200e3)**3
ZERO = (0., 0., 0.)


def match(t, local=ZERO):
    """V_port minus the velocity of a lever turning with Edda at the local site."""
    a = n*(t-307)
    r = combination((cos(a), r0), (sin(a)/n, V0))
    v = combination((-n*sin(a), r0), (cos(a), V0))
    return sub(v, cross(omega, add(r, local)))


def bound(a, b, site=200e3):
    # A conservative mismatch bound over a circular arc about the matched instant.
    # V - Ω×r = -(n r0 + Ω×V0 / n) sin(n(t-307)).
    alpha = max(abs(a-307), abs(b-307))*n
    return norm(add(mul(n, r0), mul(1/n, cross(omega, V0))))*min(1, alpha) + norm(omega)*site


def recoil(j, angular=0):
    return j*j/(2*planet_mass)+((R+200e3)*j+angular)**2/(2*planet_I)


def shadow():
    axial = dot(centre, sun)
    perp = norm(cross(centre, sun))
    # The shader uses chord length for the outer photospheric boundary.
    alpha = 2*asin(.00376/2)
    def boundary(axis, lateral, limb):
        # Meridian coordinates increase away from the star and off its axis.
        # The exterior umbra starts at the tangent circle on the planet. An
        # unconstrained projection on the cone can be inside the sunlit side.
        ca, sa = cos(limb), sin(limb)
        along = max(0., axis*ca-lateral*sa)
        if limb:
            along = min(along, radius/tan(limb))
        rim_x, rim_y = radius*sa+along*ca, radius*ca-along*sa
        return hypot(axis-rim_x, lateral-rim_y), along

    dark, point_tangent = boundary(axial, perp, 0.)
    outer, full_tangent = boundary(axial, perp, alpha)
    # The sky is deliberately camera-relative across the entire port. Report
    # how much the answer shifts if the gate's local translation is applied.
    physical = sub(centre, GATE)
    gate_dark, _ = boundary(dot(physical, sun), norm(cross(physical, sun)), 0.)
    orbital_lat = asin(abs(dot(sun, unit(cross(r0, V0)))))
    planet_angle = asin(radius/R)
    ring_offset = abs(dot(centre, pole))
    # The line to the limiting rim must stay outside the body. Its scalar
    # projection onto the outward normal is smallest at the rim itself.
    check(point_tangent == full_tangent == 0 and perp > radius
          and axial*sin(alpha)+perp*cos(alpha) > radius and outer > dark > perp-radius
          and orbital_lat > planet_angle+alpha,
          "Closest shadow is at Edda’s rim and the reference orbit stays outside eclipse")
    for name, key, value, label in [
        ("Star to Edda separation", "sep", degrees(acos(axial/R)), "deg"),
        ("Edda angular radius", "angle", degrees(planet_angle), "deg"),
        ("Signed centre projection toward star", "axial", axial/1000, "km"),
        ("Normal to stellar direction", "perp", perp/1000, "km"),
        ("Lateral distance to infinite shadow cylinder", "lateral", (perp-radius)/1000, "km"),
        ("Closest geometric point shadow", "dark", dark/1000, "km"),
        ("Full eclipse including stellar limb", "umbra", outer/1000, "km"),
        ("Point shadow including local gate offset", "offset_dark", gate_dark/1000, "km"),
        ("Star elevation above reference orbital plane", "beta", degrees(orbital_lat), "deg"),
        ("Closest angular gap between limbs on circular orbit", "orbital_gap", degrees(orbital_lat-planet_angle-alpha), "deg"),
        ("Absolute height above ring plane", "ring", ring_offset/1000, "km"),
        ("Frozen point-shadow travel at 840 m/s", "shadow_time", dark/840/3600, "h"),
        ("Frozen full-shadow travel at 840 m/s", "umbra_time", outer/840/3600, "h"),
        ("One-way 8.4 km delay", "keel_delay", length/c*1e6, "µs"),
        ("One-way 200 km delay", "port_delay", 200e3/c*1e3, "ms"),
        ("Bolometric isotropic proxy at 200 km", "proxy", idle/(4*pi*200e3**2), "W/m²"),
        ("Cold-sky shutters closed for the 360 s engagement", "blanket_loss", 360*idle/TJ, "TJ"),
        ("Time to fill idle ship bank with shutters closed", "blanket_time", bank["sound"]/idle, "s"),
    ]:
        record("J09", name, key, value, label)
    trial("J09", "Outrun shadow separation even at full orbital speed plus 840 m/s",
          dark/1000, "km", (norm(V0)+840)*349/1000, "349 s to the earliest debris, ignore braking")
    # One illustrative local optical crossing.
    # This is a visibility check rather than a model of the field controls.
    trial("J09", "Block a clock path across a 10 km gap for a 10 ms confirmation",
          10, "ms", 100/2000*1e3, "A 100 m opaque chord at 2 km/s removes 50 ms of mutual view")


def radiator():
    rows = probe("areas")
    attached = probe("fitted")
    for r in rows+attached:
        for k in ["gross_km2", "effective_km2", "mc_se_km2"]:
            r[k] = float(r[k])
    record("J08", "Total cosine-weighted samples", "rays", sum(int(r["rays"]) for r in rows), "rays")
    record("J08", "Further rays with closures and lifters", "fit_rays", sum(int(r["rays"]) for r in attached), "rays")
    missed = sum(int(r["rays"])-int(r["backed"]) for r in rows+attached)
    record("J08", "Samples discarded for absent local backing", "unbacked", missed, "rays")
    check(all(int(r["escaped"]) <= int(r["backed"]) <= int(r["rays"]) for r in rows+attached),
          "Every credited radiator ray has both a clear view and backing within 2 cm")
    states = [["case", "clock_s", "gross_km2", "direct_km2", "standard_error_km2", "lower_km2", "lower_GW"]]
    base = {"slat_in", "slat_out"}
    all_hot = base | {"slat_side", "aft_grille"}
    for key, allowed in [
        ("broad", base), ("slats", base | {"slat_side"}), ("grille", {"aft_grille"}),
        ("total", all_hot), ("extra", {"secondary"}), ("weir", {"shoulder"}), ("fitted", all_hot),
    ]:
        subset = [r for r in (attached if key == "fitted" else rows) if r["surface"] in allowed]
        times = sorted(set(r["clock_s"] for r in subset), key=float)
        rep = len(set(r["replicate"] for r in subset))
        means, limits = [], []
        for t in times:
            here = [r for r in subset if r["clock_s"] == t]
            gross = sum(r["gross_km2"] for r in here)/rep
            direct = sum(r["effective_km2"] for r in here)/rep
            se = sqrt(sum(r["mc_se_km2"]**2 for r in here))/rep
            means.append(direct)
            limits.append(direct-3*se)
            states.append([key, float(t), gross, direct, se, limits[-1], limits[-1]*flux/1000])
        record("J08", key+" gross", key+"_gross", gross, "km²")
        record("J08", key+" direct mean", key+"_mean", sum(means)/len(means), "km²")
        record("J08", key+" lowest mean less 3 SE", key+"_low", min(limits), "km²")
    output("radiation", states)
    spars = probe("spars")
    times = sorted(set(r["clock_s"] for r in spars), key=float)
    missing = 0
    for i in range(1, 5):
        for t in times:
            slot = [r for r in spars if int(r["spar"]) == i and r["clock_s"] == t]
            x = sum(float(r["effective_km2"]) for r in slot)/len(slot)
            se = sqrt(sum(float(r["mc_se_km2"])**2 for r in slot))/len(slot)
            missing = max(missing, x+3*se)
    effective = min(metrics["total_low"], metrics["fitted_low"])*1e6
    required = idle/flux
    # Power is bought at the dock. Station-side conversion heat is excluded
    # from the ship and tested again below with the onboard plant supplying it.
    charge_heat = charge_power*(1-charge_eta)
    added = charge_power*(1/plant_eta-1)
    capacity = effective*flux
    damaged = capacity-missing*1e6*flux
    twice = capacity-2*missing*1e6*flux
    bare = metrics["slats_low"]*1e6*flux
    for name, key, value, label in [
        ("Usable Weir bank", "weir_bank", bank["tender"]/TJ, "TJ"),
        ("Usable Sounding bank", "sound_bank", bank["sound"]/TJ, "TJ"),
        ("Idle area required", "idle_area", required/1e6, "km²"),
        ("Required fraction of two broad faces", "need_broad", required/1e6/metrics["broad_gross"], "fraction"),
        ("Measured fraction of two broad faces", "got_broad", metrics["broad_mean"]/metrics["broad_gross"], "fraction"),
        ("Largest spar upper direct area", "missing", missing, "km²"),
        ("Parent alone", "parent_rejection", metrics["total_low"]*flux/1000, "GW"),
        ("Intact with all fittings", "cool", capacity/GW, "GW"),
        ("Lost spar rejection", "damaged", damaged/GW, "GW"),
        ("Two lost spars at worst single loss", "two_spars", twice/GW, "GW"),
        ("Without either aft outlet before closures", "no_grilles", bare/GW, "GW"),
        ("Weir shoulders", "weir_cool", metrics["weir_low"]*flux/1000, "GW"),
        ("Thermal load during 72 h charge", "recharge", (idle+charge_heat+external_heat)/GW, "GW"),
        ("Heat left at the dock", "shore", added/GW, "GW"),
        ("Shortest self-charge limited by heat and plant only", "alone",
         store/min(rated-baseline,(capacity-idle-external_heat)/(1/plant_eta-charge_eta))/charge_eta/3600, "h"),
        ("Extra thermal load with six roots", "field_waste", field_heat/GW, "GW"),
        ("Additional heat if all six roots active for full turn", "six", 28*field_heat/TJ, "TJ"),
        ("Unrejected idle heat with one spar lost over 24 h", "idle_deficit", max(0., idle+external_heat-damaged)*86400/TJ, "TJ"),
        ("Unrejected idle heat with two spars lost over 24 h", "double_deficit", max(0., idle+external_heat-twice)*86400/TJ, "TJ")
    ]:
        record("J08", name, key, value, label)
    trial("J08", "Broad faces alone", idle/GW, "GW", metrics["broad_low"]*flux/1000, "Direct sky views on both sides")
    trial("J08", "Broad and narrow faces without aft outlets", idle/GW, "GW", bare/GW, "Bare parent at idle")
    trial("J08", "Dock charging without aft outlets", metrics["recharge"], "GW", bare/GW, "Before closure losses")
    trial("J08", "Three days of charging", metrics["recharge"], "GW", capacity/GW, "Only direct cold-sky views credited")
    trial("J08", "Three days charging from onboard plant", metrics["recharge"]+added/GW, "GW", capacity/GW, "Includes plant waste")
    trial("J08", "One spar lost, charging", metrics["recharge"], "GW", damaged/GW, "Fouling stays for the full charge")
    trial("J08", "Two spars lost, charging", metrics["recharge"], "GW", twice/GW, "Subtract the largest spar twice")
    trial("J08", "Continuous six-root operation", (idle+field_heat+external_heat)/GW, "GW", capacity/GW, "Transient screens only")
    check(capacity > idle+charge_heat+external_heat, "All credited surfaces together support three-day charging")
    check(metrics["broad_low"]*1e6*flux < idle, "The broad faces alone cannot support idle services")


def sunlight():
    """Incident starlight on the registered rectangular envelope, not radiant output.

    The projected area of an oriented cuboid is a sum of three visible faces.
    A Cauchy bound on this sum covers every orientation. The ship outline has
    gaps, and a separate 10% allowance tests moving projections past the box.
    """
    faces = (width*height, length*width, length*height)
    all_angles = norm(faces)
    def area(t):
        x, y, *_ = attitude(t)
        return sum(a*abs(dot(sun, d)) for a, d in zip(faces, (x, y, cross(x, y))))
    maximum, clock = max((area(i/4), i/4) for i in range(307*4+1))
    # Midpoint of the artistic solar limb for bolometric irradiance.
    nominal = sigma*5020.38**4*sin(.00339)**2
    high = sigma*5098**4*sin(.00339)**2
    self_absorption = .35
    assigned = nominal*maximum*self_absorption
    pessimistic = high*1.10*all_angles*self_absorption
    for name, key, value, label in [
        ("Nominal direct stellar irradiance", "solar_nominal", nominal, "W/m²"),
        ("Hotter stellar sensitivity", "solar_high", high, "W/m²"),
        ("Bounding box maximum projection sampled", "sunlit", maximum/1e6, "km²"),
        ("Maximum projection sample time", "sunlit_at", clock, "s"),
        ("All-attitude projected area bound", "sun_limit", all_angles/1e6, "km²"),
        ("Absorbed direct starlight at sampled maximum", "star_load", assigned/GW, "GW"),
        ("Upper direct load at 35 percent absorption", "hot_load", pessimistic/GW, "GW")
    ]:
        record("J08", name, key, value, label)
    for fraction in (.35, .70):
        trial("J08", f"Absorb {100*fraction:g}% of direct stellar flux",
              high*1.10*all_angles*fraction/GW, "GW", external_heat/GW,
              "Hotter star, 10% extra projected area, before diffuse and parasitic loads")


# Local branch model. Energy is in GJ, power in GW. The selected initial
# condition and transit time reproduce a scripted shot, not a material test.
LEAD, INLET, STRIKE, LOCAL, TRIP = 109.30, 179.50, 183.70, 6e6, 185.12
DELAY, LEVEL, SEED = 450/250, 100., 38.
LIMIT = LOCAL*cp*delta_T/GJ


def branch(t, diverted=0., spare=0., lag=0., speedup=1., seed=SEED):
    """Heat stored downstream of a vulnerable joint. Stop transfer on the strike.
    A relief valve opens on a pressure equivalent to 300 GJ. Its backup can take
    some of the incoming flow from that instant, subject to the added delay.
    """
    t0 = INLET + DELAY
    t1 = STRIKE - diverted + DELAY
    power = LEVEL*speedup
    reached = min(max(t-t0, 0.), t1-t0)
    relief_opens = (300.-seed)/power + lag
    returned = min(spare, power)*max(0., reached-relief_opens)
    return seed*min(1., max(0., (t-LEAD)/(t0-LEAD))) + power*reached - returned


def cooling():
    baseline_arrival = INLET + DELAY
    tail = STRIKE + DELAY
    hot = branch(STRIKE)
    left = branch(tail)-hot
    fracture = STRIKE + (LIMIT-hot)/LEVEL
    relief_time = tail - baseline_arrival - (300.-SEED)/LEVEL
    addon = (hot+left-LIMIT)*GJ/(cp*delta_T)
    sustained = (LIMIT-SEED)/(STRIKE-INLET)
    # Shot 26, fitted Weir coordinates in metres. Check both cue positions
    # against the fixed hull as well as the direct distance between them.
    strike = (-473., 171.060, 363.060)
    vent = (-256., 79., 493.898)
    chord = norm(sub(strike, vent))
    check(max(dimensions["strike_surface"], dimensions["vent_surface"]) < .001
          and abs(chord-dimensions["weir_chord"]) < .001
          and abs(chord-dimensions["weir_skin_chord"]) < .001
          and dimensions["weir_skin_chord"] < 450.,
          "The measured shoulder endpoints can accommodate a bent 450 m return")
    for name, key, value, label in [
        ("Reachable local protection mass", "local", LOCAL/1000, "t"),
        ("Reachable fraction of active Weir buffer", "local_frac", LOCAL/bays["tender", 9]/active, "fraction"),
        ("Local onset of distress", "onset", baseline_arrival, "s"),
        ("Hit and source disconnection", "trip", STRIKE, "s"),
        ("Local load at disconnection", "hot", hot, "GJ"),
        ("Heat committed but still upstream", "left", left, "GJ"),
        ("Local threshold", "limit", LIMIT, "GJ"),
        ("Unrelieved terminal load", "final_load", hot+left, "GJ"),
        ("Predicted first failure", "break", fracture, "s"),
        ("Latest stop before overload", "latest", STRIKE-(hot+left-LIMIT)/LEVEL, "s"),
        ("Minimum immediate reroute", "reroute", (hot+left-LIMIT)/DELAY, "GW"),
        ("Relief required once normal valve opens", "pressure", (hot+left-LIMIT)/relief_time, "GW"),
        ("Direct chord between second hit and failed coupling", "chord", chord, "m"),
        ("Nearest fixed mesh to hit focus", "strike_skin", dimensions["strike_surface"], "m"),
        ("Nearest fixed mesh to primary vent origin", "vent_skin", dimensions["vent_surface"], "m"),
        ("Nearest-surface chord between cues", "skin_chord", dimensions["weir_skin_chord"], "m"),
        ("Same duration limiting power", "limit_power", sustained, "GW"),
        ("Larger local sink at original temperature rise", "mod", addon/1000, "t"),
        ("Fraction of whole installed Weir buffer", "mod_share", addon/bays["tender", 9]*100, "percent"),
        ("Extra allocation at all ten shoulder units", "refit", 10*addon/active/1000, "t"),
        ("Excess margin with 20 percent larger buffer", "plus20", 1.2*LIMIT-hot-left, "GJ"),
        ("Heat equivalent per second, no credit for radiation", "massrate", LEVEL*GJ/(cp*delta_T), "kg/s"),
        ("Whole-ship allowance with no radiant cooling", "all_buffer", bays["tender", 9]*cp*delta_T/TJ, "TJ"),
        ("Equivalent full-load thermal time for a single Weir", "weir_time", bank["tender"]/(LEVEL*GW), "s"),
        ("All 18 sharing one 100 GW stream ideally", "weir_rotation", count["tender"]*bank["tender"]/(LEVEL*GW), "s"),
        ("All 18 split one stream per ark ideally", "three_rotation", count["tender"]*bank["tender"]/(3*LEVEL*GW), "s")
    ]:
        record("J08", name, key, value, label)
    check(abs(fracture-TRIP) < 1e-8, "The isolated branch reaches failure at 185.12 s")
    check(abs(left-180) < 1e-8 and branch(tail, spare=30) < LIMIT,
          "A 30 GW independent exit saves this branch with the same thermal input")
    scenarios = [
        ("Damaged manifold", {}, "All heat already committed is still arriving"),
        ("Trip every source on the hit", {}, "The baseline already does this"),
        ("Two additional upstream roots", {}, "No extra exit downstream of the break"),
        ("Fresh donor after impact", {}, "Restores coverage elsewhere but leaves the old line full"),
        ("Independent 30 GW exit", dict(spare=30), "Normal relief begins at the 300 GJ setting"),
        ("Independent 20 GW exit", dict(spare=20), "Insufficient return capacity"),
        ("30 GW exit delayed by half a second", dict(spare=30, lag=.5), "The duty window closes"),
        ("Source stops 0.40 s before impact", dict(diverted=.40), "The carrier gives up the last local cover"),
        ("Source stops 0.30 s before impact", dict(diverted=.30), "There is still too much heat on the way"),
        ("Last stream 20 percent lower", dict(speedup=.8), "Possible if the original strike is weaker"),
        ("Last stream limited to 91 GW", dict(speedup=.91), "Still slightly over"),
        ("Last stream limited to 90 GW", dict(speedup=.90), "42 GJ of expected return work must be avoided"),
        ("Last stream split equally before the local throat", dict(speedup=.5), "Requires a second local path"),
        ("Last stream 20 percent higher", dict(speedup=1.2), "Same damaged exit")
    ]
    for name, settings, why in scenarios:
        trial("J08", name, branch(tail, **settings), "GJ", LIMIT, why)
    for x in (500, 543, 1200):
        trial("J08", f"Move {x} active tonnes to this shoulder", hot+left, "GJ", LIMIT+x*1000*cp*delta_T/GJ,
              "Permanent redesign, no way to redirect material after isolation")
    trial("J08", "Emergency ejector accepting trapped heat at 25 GW", hot+left-DELAY*25,
          "GJ", LIMIT, "An independent outlet functioning from impact would save the ship")
    heat = [["second", "in_flight_GJ", "isolated_GJ", "healthy_GJ", "early_stop_GJ", "isolated_rise_K", "state"]]
    for i in range(351):
        t = round(179+i*.02, 2)
        ahead = LEVEL*(min(STRIKE, max(t, INLET))-min(STRIKE, max(t-DELAY, INLET)))
        heat.append([t, ahead, branch(t), branch(t, spare=30), branch(t, diverted=.4),
                     branch(t)*GJ/LOCAL/cp, "would breach" if t >= fracture-1e-8 else "isolated" if t >= STRIKE else "connected"])
    output("branch", heat)


def bearing_motion():
    """Independent geometry input for J07 and the steering solver."""
    # The fraction of 22 assigned to heads, and the cubic scaling law, are
    # design choices under challenge. Fixed heads never grow in this example.
    basic = .60*bays["sound", 22]
    shares = [x**3 for x in (1.72, 1.32, 1.2, .85)]
    moving = basic*sum(shares[:3])/sum(shares)
    aft = basic*shares[0]/sum(shares)
    peak = .5*moving*dimensions["aft_radius"]**2*(.35*.85)**2
    return moving, aft, peak


def bearing():
    d = dimensions
    moving, aft, peak_K = bearing_motion()
    foundry = bays["sound", 17]
    extra = moving*(sqrt(2)**3-1)
    linear = d["aft_keepout"]/d["aft_sweep"]
    # All moving mass at the widest rotating vertex overstates rotor work.
    turns = ceil(307*.35/pi)+1  # cos² kinetic-energy cycles, plus one boundary
    for name, key, value, label in [
        ("Aft collar diameter in axial scaling", "aft_collar", d["aft_collar"], "m"),
        ("Structural half-strip", "strip", d["aft_keepout"], "m"),
        ("Full yaw projected reach", "sweep", d["aft_sweep"], "m"),
        ("Permitted scale factor", "scale", linear, "ratio"),
        ("Projected area factor within strip", "area_factor", linear**2, "ratio"),
        ("Growth on doubling all six areas", "growth", extra/Mt, "Mt"),
        ("Growth on doubling aft pair only", "pair", aft*(sqrt(2)**3-1)/Mt, "Mt"),
        ("Six moving heads allowance", "heads", moving/Mt, "Mt"),
        ("Foundry", "foundry", foundry/Mt, "Mt"),
        ("Pulse store doubling", "double_store", bays["sound", 8]/Mt, "Mt"),
        ("Substitute foundry with store at present density", "swap_store", foundry*store/bays["sound", 8]/PJ, "PJ"),
        ("Increase of two roots if mass scales linearly", "two_roots", 2*bays["sound", 23]/6/Mt, "Mt"),
        ("Doubled plant in 28 seconds", "double_energy", 2*rated*28/TJ, "TJ"),
        ("Full doubled thermal flux at same area", "double_temperature", temp*2**.25, "K"),
        ("Single-head upper rotating radius", "arm", d["aft_radius"], "m"),
        ("All heads maximum spin energy", "head_kinetic", peak_K/TJ, "TJ"),
        ("Positive angular work bound", "head_plus", peak_K*turns/TJ, "TJ"),
        ("Simultaneous slew power bound", "head_peak", .35*peak_K/TW, "TW"),
    ]:
        record("J07", name, key, value, label)
    trial("J07", "Double area at full sweep", sqrt(2)*d["aft_sweep"], "m", d["aft_keepout"], "Projected side clearance only")
    trial("J07", "Double area and reduce yaw to 0.50 rad", sqrt(2)*d["aft_narrow"], "m", d["aft_keepout"], "Possible if narrow pointing is acceptable")
    trial("J07", "Double linear aperture at reduced yaw", 2*d["aft_narrow"], "m", d["aft_keepout"], "Same bearing axis")
    for label, cost, explanation in [
        ("Larger aft pair from foundry", aft*(sqrt(2)**3-1), "With restricted traverse"),
        ("All moving pairs from foundry", extra, "No spare mass for foundations"),
        ("Duplicate conversion plant", bays["sound", 4], "No direct gain in pulse discharge rate"),
        ("Duplicate reservoir", bays["sound", 8], "Doubles capacity but no extra sinks"),
        ("Two extra shield roots", bays["sound", 23]/3, "Possible in refit, old local outlet remains"),
        ("Duplicate shield exchange", bays["sound", 23], "Before extra pipe routes"),
    ]:
        trial("J07", label, cost/Mt, "Mt", foundry/Mt, explanation)
    return peak_K, turns


def drop(t):
    d = max(t-213.25, 0.)
    a = (11.22, -7.46, .62)
    p = add(MOUTH, (-11520+273*(t-212), 5270, -1200))
    return add(p, mul(.5*d*d, a)), add((273, 0, 0), mul(d, a)), a


def optical():
    impact = (.28+.384+1.089)*1000
    station = norm(sub(GATE, MOUTH))
    taper = impact*7.89
    rs = 2*impact/sqrt(27.)
    hypothetical = rs*c*c/(2*G)
    rows = probe("contacts")
    contacts = [r for r in rows if 213.25 <= float(r["second"]) < 225.56 and float(r["donor_box_gap_km"]) > 0]
    near = min(contacts, key=lambda r: float(r["other_box_gap_km"]))
    turn = min(contacts, key=lambda r: float(r["other_min_angle_deg"]))
    visits = [["other", "second", "shot", "other_box_gap_km", "donor_box_gap_km", "other_min_angle_deg"]]
    for hull in ["picket", "writ", "judge", "thorn", "tender", "ark", "sound"]:
        seen = [r for r in rows if r["nearest_other"].startswith(hull+"-") and 213.25 <= float(r["second"]) <= 317.41]
        if seen:
            best = min(seen, key=lambda r: float(r["other_box_gap_km"]))
            visits.append([best[k] for k in ("nearest_other", "second", "shot", "other_box_gap_km", "donor_box_gap_km", "other_min_angle_deg")])
    output("encounters", visits)
    start, finish = 213.25, 225.56
    p0, v0, a = drop(start)
    p, v, _ = drop(finish)
    J = mass["tender"]*norm(sub(v, v0))
    work = mass["tender"]*(dot(v, v)-dot(v0, v0))/2
    power = mass["tender"]*dot(a, v)
    # The held ship is an accidental load on the station's quarantine loop.
    # A bound for one half of the frame taking all of the force before the other.
    transmitted = .5*mass["tender"]*norm(a)
    handle = J*bound(start, finish)+recoil(J)
    for name, key, value, label in [
        ("Critical optical impact", "impact", impact, "m"),
        ("Deflection taper end", "taper", taper/1000, "km"),
        ("Centre of apparatus", "station", station/1000, "km"),
        ("Closest fixed gate vertex", "gate_face", dimensions["fixed_gate_vertex_from_mouth"], "km"),
        ("Equivalent Schwarzschild radius", "rs", rs, "m"),
        ("Impossible local mass", "hole", hypothetical/solar_mass, "solar masses"),
        ("Impossible acceleration at station", "fake_g", G*hypothetical/station**2, "m/s²"),
        ("Connected Weir acceleration", "pull", norm(a), "m/s²"),
        ("Connected Weir total force", "load", mass["tender"]*norm(a)/1e9, "GN"),
        ("Half-frame load scale", "half_load", transmitted/1e9, "GN"),
        ("Connected Weir added impulse", "held_j", J, "N s"),
        ("Connected Weir work until first separation", "held_work", work/PJ, "PJ"),
        ("Pre-separation peak mechanical power", "held_peak", power/TW, "TW"),
        ("Conservative reaction correction", "held_frame", handle/TJ, "TJ"),
        ("Load displacement versus free coast", "miss", norm(a)*(finish-start)**2/2, "m"),
        ("Closest sampled bystander during lock", "bystander", float(near["other_box_gap_km"]), "km"),
        ("Bystander encounter time", "near_t", float(near["second"]), "s"),
        ("Donor distance same instant", "held_distance", float(near["donor_box_gap_km"]), "km"),
        ("Smallest sampled centre angle", "angle_min", float(turn["other_min_angle_deg"]), "deg"),
        ("Other box distance to held centre", "hold_min", min(float(r["other_gap_to_donor_center_km"]) for r in contacts), "km"),
    ]:
        record("J10", name, key, value, label)
    check(metrics["gate_face"]*1000 < taper < station, "Station structure does enter the optical image's transverse scale")
    check(metrics["bystander"] < metrics["held_distance"], "Distance alone cannot select the stressed Weir")
    trial("J10", "Use distance to select Weir without nearer craft", metrics["held_distance"], "km",
          metrics["bystander"], "Other intact craft pass inside any such radius")
    trial("J10", "Uniformly push both halves of an unbroken ship", 0, "GN", 50,
          "Balanced force through the centre gives no extra axial reaction")
    trial("J10", "Load only one half through the caught return", transmitted/1e9, "GN", 50,
          "Illustrative 50 GN sustained rating, no claim of instantaneous fracture")


# The fitted path and rotation duplicate src/blocking.inl in double precision.
# Position, attitude and passenger coordinates are checked against the C++ cast.
p0 = 19010., 4130., 5862.
v0 = 190., 0., -2.
p3 = sub(MOUTH, mul(5400., COLD))
v3 = mul(840., COLD)
p1 = add(p0, mul(28/3, v0))
p2 = sub(p3, mul(28/3, v3))
I = mul(dry/12, (height**2+width**2, length**2+width**2, length**2+height**2))


def coast(t):
    if t <= 279:
        return add(p0, mul(t-279, v0)), v0
    if t >= 307:
        return add(p3, mul(t-307, v3)), v3
    q = (t-279)/28
    u = 1-q
    pos = combination((u**3, p0), (3*u*u*q, p1), (3*q*q*u, p2), (q**3, p3))
    vel = combination((3*u*u/28, sub(p1, p0)), (6*q*u/28, sub(p2, p1)), (3*q*q/28, sub(p3, p2)))
    return pos, vel


def axes(t):
    early, de = ramp(188, 210, t)[:2]
    one, d1 = ramp(250, 274, t)[:2]
    two, d2 = ramp(273, 305, t)[:2]
    elevate, dp = ramp(257, 299, t)[:2]
    swing, dy = ramp(267, 302, t)[:2]
    roll = radians(-3.5+2.3*sin(t*.029)+5*early-15.3*one+29*two)
    rd = radians(2.3*.029*cos(t*.029)+5*de-15.3*d1+29*d2)
    pitch = radians(1.4*sin(.022*t)-56.7*elevate)
    pd = radians(1.4*.022*cos(.022*t)-56.7*dp)
    yaw = radians(.83+1.61*sin(.014*t)+39.61*swing)
    yd = radians(1.61*.014*cos(.014*t)+39.61*dy)
    sy, cy, sp, co, sr, cr = sin(yaw), cos(yaw), sin(pitch), cos(pitch), sin(roll), cos(roll)
    fore = (cy*co, sp, -sy*co)
    up = (sy*sr-cy*sp*cr, co*cr, cy*sr+sy*sp*cr)
    w = (rd+sp*yd, cr*co*yd+sr*pd, cr*pd-sr*co*yd)
    return fore, up, w


def attitude(t):
    fore, up, w = axes(t)
    angular = tuple(i*j for i, j in zip(I, w))
    global_L = combination((angular[0], fore), (angular[1], up), (angular[2], cross(fore, up)))
    return fore, up, .5*dot(angular, w), global_L, norm(w)


ARKS = ((0, 940, -1410), (-3340, -1550, 3570), (-5340, 3680, -5220))


def ark(t, j):
    r, dr, ddr = ramp(318, 328, t)
    u = max(0, t-322)
    x = -42000+208*t+193*u*u+ARKS[j][0]+j*710*r
    return x, 208+386*u+j*710*dr, 386*(t >= 322)+j*710*ddr


def verify_paths():
    poserr, roterr = 0., 0.
    for row in probe("positions"):
        t = float(row["second"])
        def vector(names):
            return tuple(float(row[k]) for k in names.split())
        sim = mul(1000, vector("x_km y_km z_km"))
        fwd, up, *_ = attitude(t)
        poserr = max(poserr, norm(sub(sim, coast(t)[0])))
        roterr = max(roterr, norm(sub(fwd, vector("forward_x forward_y forward_z"))),
                     norm(sub(up, vector("up_x up_y up_z"))))
        for j in range(3):
            poserr = max(poserr, abs(ark(t, j)[0]-1000*float(row["ark%d_km" % j])))
        if t <= 225.56:
            poserr = max(poserr, norm(sub(drop(t)[0], mul(1000, vector("weir_x_km weir_y_km weir_z_km")))))
    record("J11", "Largest probe position discrepancy", "poserr", poserr, "m")
    record("J11", "Largest probe rotated-axis discrepancy", "roterr", roterr, "unit chord")
    check(poserr < .03 and roterr < 2e-6, "Independent paths match C++ actors within 3 cm at all 265 half-second stations")
    check(norm(sub(mul(3/28, sub(p3, p2)), v3)) < 1e-9 and norm(sub(mul(3/28, sub(p1, p0)), v0)) < 1e-9,
          "Both velocity joins into the final burn are continuous")


def integrate(dt, save=False):
    """Separate sources permit regeneration without charging net-work losses twice.

    We also report an unsigned envelope. Any available help from the rotating
    reference is ignored, while the opposing sign counts as positive work.
    """
    rows = [["second", "speed_m_s", "port_acceleration_m_s2", "turn_GJ", "net_translation_PJ",
             "pulse_PW", "mismatch_m_s", "upper_reaction_TJ", "gain_PJ", "brake_PJ", "loss_TJ"]]
    P, V = coast(0)
    _, _, K, L, _ = attitude(0)
    plus = minus = rot_plus = rot_minus = peak = work = upper = tide = j = ang = 0.
    high_K = max_force = max_torque = speed_diff = max_omega = power_t = 0.
    for i in range(1, round(307/dt)+1):
        t = i*dt
        p, v = coast(t)
        _, _, k, h, rate = attitude(t)
        dp = mul(dry, sub(v, V))
        dh = sub(h, L)
        relative = match(t-dt/2, mul(.5, add(p, P)))
        # Signed exchange in local falling coordinates. J×r and spin changes
        # contribute the opposite torque to the massive external reference.
        orientation = dot(omega, dh)
        work += dot(relative, dp)-orientation
        correction = norm(relative)*norm(dp)+norm(omega)*norm(dh)
        upper += correction
        j += norm(dp)
        ang += norm(dh)
        if t > 279:
            speed_diff = max(speed_diff, norm(relative))
            tide += dt*dry*tidal*max(norm(p), norm(P))*(max(norm(v), norm(V))+norm(relative))
        dK = dry*(dot(v, v)-dot(V, V))/2
        dk = k-K
        plus += max(0, dK)
        minus += max(0, -dK)
        rot_plus += max(0, dk)
        rot_minus += max(0, -dk)
        debit = (max(0, dK)+max(0, dk)+correction)/(1-loss)/dt
        if debit > peak:
            peak, power_t = debit, t
        high_K = max(high_K, k)
        max_force = max(max_force, norm(dp)/dt)
        max_torque = max(max_torque, norm(dh)/dt)
        max_omega = max(max_omega, rate)
        if save and i % round(.25/dt) == 0 and t >= 249:
            gross, recovered = plus+rot_plus+upper+tide, minus+rot_minus
            heat = loss*(gross/(1-loss)+recovered)
            rows.append([t, norm(v), norm(dp)/dry/dt, k/GJ, (plus-minus)/PJ, debit/PW, norm(relative),
                         upper/TJ, gross/PJ, recovered/PJ, heat/TJ])
        P, V, K, L = p, v, k, h
    if save:
        output("turn", rows)
    return dict(plus=plus, minus=minus, turn_plus=rot_plus, turn_minus=rot_minus, signed=work, upper=upper,
                tide=tide, j=j, ang=ang, peak=peak, peak_t=power_t, peak_spin=high_K, max_force=max_force,
                max_torque=max_torque, max_omega=max_omega, mismatch=speed_diff, recoil=recoil(j, ang))


def fleet_flights():
    """Use measured motion in the port frame, plus release in each parent frame.

    Positive and negative terms are rounded separately against the preferred
    answer. A spare 3% is much larger than the difference between probe steps.
    """
    rows = probe("flights")
    lanes = probe("drive/lanes")
    feed = read("research/constraints/feed.csv")
    ledger = {}
    for hull, home, release, label in [("needle", "sound", 900., "Gannet"), ("razor", "judge", 628., "Vane")]:
        series = sorted((r for r in rows if r["hull"] == hull), key=lambda r: float(r["dt_s"]))
        first, second = series[:2]
        f = {k: float(x) for k, x in first.items() if k != "hull"}
        guide = {r["measure"]: float(r["value"]) for r in feed if r["craft"] == hull}
        spins = sorted((r for r in lanes if r["hull"] == hull), key=lambda r: float(r["dt_s"]))
        spin = {k: float(x) for k, x in spins[0].items() if k != "hull"}
        overlap = next(r for r in spins if float(r["dt_s"]) == f["dt_s"])
        spin_diff = max(abs(float(spins[1][k])/spin[k]-1) for k in ("spin_gain_J_kg_sum", "spin_brake_J_kg_sum"))
        check(spin_diff < .03 and abs(float(overlap["sum_dv_m_s"])/f["sum_dv_m_s"]-1) < .015,
              label+" angular work settles within 3% and the two trajectory probes agree on impulse within 1.5%")
        check(abs(f["release_m_s"]-release) < .001 and f["count"] == count[hull], label+" launch contract matches the shot")
        diff = max(abs(float(second[k])/f[k]-1) for k in ("sum_gain_J_kg", "sum_brake_J_kg", "sum_dv_m_s"))
        check(diff < .015, label+" work and impulse change less than 1.5% on halving the sample interval")
        launch = .5*count[hull]*mass[hull]*release**2
        launch_j = count[hull]*mass[hull]*release
        merge = guide["merge_energy_each_way"]*TJ
        tip = guide["tip_energy_each_way"]*TJ
        shuttle = merge+tip
        _, guide_heat = deposit(shuttle, shuttle, loss)
        check(abs(guide["release_energy"]*TJ-launch) < 1e3 and
              abs(guide["merge_plus_tip_heat"]*GJ-guide_heat) < 10 and
              guide["parents"] == count[home] and guide["vehicles"] == count[hull],
              label+" release, staging heat, parent and vehicle counts agree with the timed feed")
        # Initial release measured in the parent frame. Matched opposite launch
        # impulses cancel for Gannets. Each red parent has one outboard cluster.
        parent_kick = 0 if hull == "needle" else launch_j/count[home]/mass[home]
        kick_energy = .5*count[home]*mass[home]*parent_kick**2
        step = (f["last_s"]-f["first_s"])/(count[hull]-1)
        absolute = f["sum_dv_m_s"]*mass[hull]
        gain = f["sum_gain_J_kg"]*mass[hull]
        brake = f["sum_brake_J_kg"]*mass[hull]
        spin_gain = mass[hull]*spin["spin_gain_J_kg_sum"]
        spin_brake = mass[hull]*spin["spin_brake_J_kg_sum"]
        # Carry at the end of the short parent track already changes measured
        # post-release work. The separate cross term below applies at ejection.
        drift = hypot(190, 2) if hull == "needle" else hypot(52, 41)
        radius_home = .5*hypot(*(float(ships[home][k]) for k in ("length", "beam", "height")))
        frame = drift+.008*radius_home
        # The launch guide uses the parent as its local reaction partner. Count
        # only the resulting net axial impulse against the distant reference.
        mismatch = bound(guide["first_move"], 190)
        correction = mismatch*(1.03*absolute+launch_j)
        correction += recoil(1.03*absolute+launch_j)
        spare = frame*launch_j
        # Tip attitude h=tau*S(x). |h'| <= 1, total variation of h' = 23/9.
        # Angular rate and acceleration against virtual time must remain
        # below 0.28 rad/s and 2 rad/s². Include the parent on both axes.
        r2 = .25*sum(float(ships[hull][k])**2 for k in ("length", "beam", "height"))
        turn_factor = mass[hull]*r2*(.28+.008)
        tip_spin = count[hull]*turn_factor*(.28*23/9+2.1*.12)
        # I <= mR². Integrating |omega| |alpha| bounds total work in
        # either direction. Charge it once with no return.
        tip_rate = turn_factor*(.28*(3.75+10/sqrt(3))/.12+2.1)
        # A 200 km patch bounds tidal acceleration during every fitted exit.
        gravity = mass[hull]*count[hull]*tidal*200e3*40*(f["max_m_s"]+200)
        gross = launch+shuttle+kick_energy+spare+tip_spin+1.03*(gain+spin_gain)+correction+gravity
        back = shuttle+.97*(brake+spin_brake)
        ledger[hull] = (gross, back)
        rate = launch/(step*count[hull])
        # Use the feed's independently counted maximum simultaneous stages.
        # Bound cross terms by parent speed plus reference mismatch, even
        # when the opposed slots or paired lateral impulses would cancel.
        concurrency = lambda t: ceil((t+.00008)/(step*count[home]))
        stack = guide["stack_t"]
        active_tips = concurrency(.12)
        force = mass[hull]*(guide["longest_column"]*concurrency(stack)*1.5*guide["stack_speed"]/stack+
                            guide["axial_concurrent_cap"]*guide["peak_axial_acceleration"]+
                            guide["merge_concurrent_cap"]*guide["peak_side_acceleration"]+
                            active_tips*guide["tip_acceleration"])
        feed_peak = guide["parent_positive_power_bound"]*TW
        upstream = (force*(frame+mismatch+parent_kick)+active_tips*tip_rate)/(1-loss)
        # A sum of noncoincident bounds and measured 62.5 ms bins. Include
        # brake throughput and all craft spinning at their separate maxima.
        spin_rate = count[hull]/count[home]*mass[hull]*spin["turn_rad_s"]*spin["torque_Nm_kg"]
        chase = 1.03*(mass[hull]*(f["single_parent_abs_J_kg_s"]+
                       mismatch*f["single_parent_abs_dv_m_s2"])+spin_rate)/(1-loss)
        group_peak = feed_peak+upstream+chase
        group_debit, group_heat = deposit(gross, back, loss)
        # Red parent totals need not be balanced. Even assigning the entire
        # flight charge to a single parent tests the allocation conservatively.
        available = store*bays[home, 8]/bays["sound", 8]
        for name, key, value, units in [
            ("release", "release", launch/TJ, "TJ"),
            ("release per parent", "per_parent", launch/count[home]/TJ, "TJ"),
            ("release mean power", "rate", rate/TW, "TW"),
            ("merge work in each direction", "merge", merge/TJ, "TJ"),
            ("terminal work in each direction", "tip", tip/TJ, "TJ"),
            ("merge and tip heat", "feed_heat", guide_heat/GJ, "GJ"),
            ("pre-release attitude work ceiling", "tip_spin", tip_spin/GJ, "GJ"),
            ("peak angular carry at the flight join", "carry", spin["angular_carry_max_m_s"], "m/s"),
            ("upper speed for release cross term", "frame", frame, "m/s"),
            ("release cross term", "alignment", spare/TJ, "TJ"),
            ("post-release spin input", "spin", spin_gain/GJ, "GJ"),
            ("post-release spin braking", "spin_back", spin_brake/GJ, "GJ"),
            ("post-release spin convergence", "spin_diff", spin_diff*100, "percent"),
            ("per-parent onboard positive rate", "feed_peak", feed_peak/TW, "TW"),
            ("per-parent additional frame and slew rate", "frame_peak", upstream/TW, "TW"),
            ("per-parent flight throughput allowance", "chase_peak", chase/TW, "TW"),
            ("per-parent combined launch sizing", "group_peak", group_peak/TW, "TW"),
            ("upper converter heat at launch sizing", "group_peak_heat", group_peak*loss/GW, "GW"),
            ("uncompensated parent speed", "kick", parent_kick, "m/s"),
            ("maximum ribbon speed", "max", f["max_m_s"], "m/s"),
            ("fitted positive work", "gain", gain/TJ, "TJ"),
            ("fitted negative work", "brake", brake/TJ, "TJ"),
            ("motion convergence", "diff", diff*100, "percent"),
            ("peak 0.5 s positive work rate", "peak", f["peak_half_second_gain_J_kg_s"]*mass[hull]/TW, "TW"),
            ("reaction allowance", "reaction", correction/TJ, "TJ"),
            ("positive envelope", "out", gross/TJ, "TJ"),
            ("energy returned before losses", "in", back/TJ, "TJ"),
            ("post-release largest one-way work", "one", f["max_gain_J_kg"]*mass[hull]/GJ, "GJ"),
            ("single store at carrier density", "cell", store*bays[hull, 8]/bays["sound", 8]/GJ, "GJ"),
            ("fleet electrical debit", "debit", group_debit/TJ, "TJ"),
            ("fleet terminal heat", "fleetheat", group_heat/TJ, "TJ")
        ]:
            record("J11", label+" "+name, hull+"_"+key, value, units)
        trial("J11", label+" pays the entire chase in one room 08",
              metrics[hull+"_one"], "GJ", metrics[hull+"_cell"], "No reuse of braking charge at this test")
        trial("J11", label+" fleet feed and flight without return",
              gross/(1-loss)/TJ, "TJ", available/TJ, "One parent, reference storage density, capacity test only")
        trial("J11", label+" fleet flight heat on a single parent",
              group_heat/TJ, "TJ", bank[home]/TJ, "Includes terminal staging and spin, full return")
        trial("J11", label+" entire return severed",
              deposit(gross, back, loss, 0.)[1]/TJ, "TJ", count[home]*bank[home]/TJ,
              "Dump all braking heat aboard even if all parent banks are free")
        trial("J11", label+" release and chase per parent",
              group_peak/TW, "TW", 100., "Stage maxima plus measured flight bins, shared 100 TW design target")
    return ledger


def deposit(positive, negative, leakage, recover=1.):
    """Electric debit and heat, with returned work counted only once."""
    draw = positive/(1-leakage)
    back = negative*recover*(1-leakage)
    heat = draw-positive + negative-back
    return draw-back, heat


def unsampled_bound(head_peak):
    """Analytic upper bound over the 28 s burn without relying on sample timing."""
    # A Bézier derivative never leaves the convex hull of its controls.
    a = 6/28**2*max(norm(add(p0, sub(p2, mul(2, p1)))), norm(add(p3, sub(p1, mul(2, p2)))))
    v = max(norm(v0), norm(v3), 3*norm(sub(p2, p1))/28)
    site = max(norm(p) for p in [p0, p1, p2, p3])
    translation = dry*(a+tidal*site)*(v+bound(279, 307, site))
    # |ramp'| ≤ 1.5/span and |ramp''| ≤ 6/span². Roll and yaw axes may
    # align, while pitch stays perpendicular to the other two.
    r = radians(2.3*.029+29*1.5/32)
    p = radians(1.4*.022+56.7*1.5/42)
    y = radians(1.61*.014+39.61*1.5/35)
    w = hypot(r+y, p)
    alpha = (radians(2.3*.029**2+29*6/32**2)+radians(1.4*.022**2+56.7*6/42**2)
             + radians(1.61*.014**2+39.61*6/35**2)+r*p+r*y+p*y)
    rotation = max(I)*(w*alpha + norm(omega)*(w**2+alpha))
    return (translation+rotation+head_peak)/(1-loss)


def lighter_shoes():
    """Replay the 16 independently scheduled Pharos shoes in Stage::lifter.

    During uncoupling, virtual progress a has derivative smoothstep. The
    carrier is followed at time t-a. After release its orientation freezes
    and the remaining centre velocity follows one straight line in velocity
    space, so positive work can be bounded without a long numerical tail.
    """
    d = dimensions
    gap = min(d[k] for k in ("pod_stationary_gap", "pod_launch_gap", "pod_departure_gap", "pod_pair_gap"))
    m = mass["pod"]
    pod_r = .5*hypot(*(float(ships["pod"][k]) for k in ("length", "beam", "height")))
    duration = 1.2
    peak = dv = cruise = heat = need = extra = disagreement = 0.
    schedule = []
    for i in range(16):
        j, side = i//2, 2*(i%2)-1
        cue = 267.29+.748*j+.254*side
        schedule.append(cue)
        slot = (-1589+303.425*j, -555, 507*side)
        off = (26*(j-3.5), -128, side*51)
        far = (-216-12.2*j, 139.9+28*j-(43*max(0, j-3) if side < 0 else 0)-(70 if i==15 else 0), 186.6*side)
        sample = 6-duration/2
        advance = 9*(1-exp(-sample/9))
        lock = cue+duration/2
        axis, up, *_ = axes(lock)
        point = combination((1, coast(lock)[0]), (sample, v0), (slot[0], axis), (slot[1], up),
                            (slot[2], cross(axis, up)), (advance, off), (sample-advance, far))
        rendered = tuple(1000*d[f"pod_{i}_{k}"] for k in "xyz")
        disagreement = max(disagreement, norm(sub(point, rendered)))
        dt, travelled = .005, 0.
        for k in range(round(duration/dt)+1):
            u = k*dt/duration
            rate = u*u*(3-2*u)
            age = k*dt*u*u*(1-.5*u)
            fore, up, omega_b = axes(cue+k*dt-age)
            rx, ry, rz = cross(omega_b, slot)
            rotation = combination((rx, fore), (ry, up), (rz, cross(fore, up)))
            relative = add(far, mul(exp(-age/9), sub(off, far)))
            velocity = combination((1, v0), (1-rate, rotation), (rate, relative))
            if k:
                change = norm(sub(velocity, previous))
                peak = max(peak, change/dt)
                travelled += change
            previous = velocity
        dv = max(dv, travelled)
        # Bound positive and negative work by their sum, count conversion
        # loss on all of it, use no braking credit. Reference error is paid
        # separately from own kinetic work.
        terminal = add(v0, far)
        delta = sub(terminal, velocity)
        fraction = min(1., max(0., -dot(velocity, delta)/dot(delta, delta)))
        bottom = add(velocity, mul(fraction, delta))
        kinetic = .5*m*(dot(velocity, velocity)+dot(terminal, terminal)-2*dot(bottom, bottom))
        cruise = max(cruise, norm(delta)/9)
        # Body roll through the end of the shot, followed by one arrest.
        # Two monotone pointing ramps, continuous rates at their joins.
        p, y, r = radians(31), radians(66), radians(22)
        pd, yd, rd = p*1.5/4.9, y*1.5/8.32, r*.19
        variation = 2*(pd+yd)+rd*(.19*87+1)+pd*y+rd*(p+y)
        rotation = m*pod_r**2*(pd+yd+rd)*variation
        allowance = m*norm(delta)*bound(cue+duration, 352)+rotation
        bill = (kinetic+allowance)/(1-loss)
        need = max(need, bill)
        heat = max(heat, bill*loss)
        extra = max(extra, rotation)
    simultaneous = max(sum(t <= q < t+duration for t in schedule) for q in schedule)
    areas = {r["hull"]: float(r["area_m2"]) for r in probe("drive/fleet")}
    ring = areas["pod"]*.90*5e6/m
    area = 1000.
    room = {r["quantity"]: float(r["value"]) for r in probe("drive/sizing")}["room03_remaining"]
    allowance = store*bays["pod", 8]/bays["sound", 8]
    # The parent fields carry the entire initial effort. No ship torque
    # from a reaction assumed on an unbudgeted passive rail.
    rating = area*.9*5e6
    electrical = area*.9*5e9
    for name, key, value, unit in [
        ("Parked lifter to hull lower bound", "pod_fixed", d["pod_stationary_gap"], "m"),
        ("First two seconds swept gap", "pod_first", d["pod_launch_gap"], "m"),
        ("Remaining swept gap through 301 s", "pod_more", d["pod_departure_gap"], "m"),
        ("Lifter pair clearance", "pod_pair", d["pod_pair_gap"], "m"),
        ("Lifter position agreement six seconds after cue", "pod_check", disagreement, "m"),
        ("Largest flash to fixed mesh offset", "pod_flash", max(d["pod_flash_0"], d["pod_flash_1"]), "m"),
        ("Witness separation from other scene boxes", "pod_receipt", d["receipt_witness_gap"], "m"),
        ("Camera separation from shot 47 bodies", "pod_eye", d["receipt_camera_gap"], "m"),
        ("Shot 47 smallest box inset at 1920 width", "pod_screen", d["receipt_box_inset"], "px"),
        ("Shot 47 smallest amber flash inset at 1920 width", "pod_lights", d["receipt_flash_inset"], "px"),
        ("Largest assisted integrated velocity change", "pod_dv", dv, "m/s"),
        ("Maximum shoe acceleration in 5 ms replay", "pod_accel", peak, "m/s²"),
        ("Peak free-flight centre acceleration", "pod_free", cruise, "m/s²"),
        ("Lifter own ring allocation", "pod_ring", ring, "m/s²"),
        ("Peak simultaneous shoes", "pod_count", simultaneous, "units"),
        ("Peak reserved shoe throughput", "pod_power", simultaneous*electrical/TW, "TW"),
        ("Post-release spin work allowance", "pod_rotation", extra/GJ, "GJ"),
        ("Post-release work per lifter", "pod_need", need/TJ, "TJ"),
        ("Lifter storage at reference density", "pod_cell", allowance/TJ, "TJ"),
        ("Post-release transient heat per lifter", "pod_heat", heat/GJ, "GJ"),
        ("Lifter heat capacity", "pod_bank", bank["pod"]/GJ, "GJ")
    ]:
        record("J11", name, key, value, unit)
    for name, value, unit, limit, why in [
        ("Lifters self-launch on own rings", peak, "m/s²", ring, "The heaviest early kick has no parent support"),
        ("Sixteen launch shoes", 16*area, "t", room, "One tonne per gross square metre from room 03 after steering"),
        ("Lifter shoe with 4 percent load margin", 1.04*peak*m/1e9, "GN", rating/1e9, "5 MN per active square metre"),
        ("Unassisted flight after 1.2 seconds", cruise, "m/s²", ring, "Coordinate acceleration of the centre"),
        ("One lifter powers its own departure trim", need/TJ, "TJ", allowance/TJ, "Ignore all braking credit"),
        ("One lifter absorbs departure losses", heat/GJ, "GJ", bank["pod"]/GJ, "No cooling credit")
    ]:
        trial("J11", name, value, unit, limit, why)
    check(gap > 0 and disagreement < .03 and 1.04*dv < 235 and cruise < ring < peak < rating/m/1.04 and 16*area < room,
          "Lifter clearances and the 1.2 s transfer pass with parent support on all sixteen shoes")
    check(need < allowance and heat < bank["pod"] and rating*(740+bound(267, 275))/(1-loss) < electrical,
          "Assisted rates, individual post-release work and transient heat fit their allocations")
    check(d["receipt_frames"] == 216 and min(d[k] for k in
          ("receipt_witness_gap", "receipt_camera_gap", "receipt_flash_inset")) > 0,
          "All 216 receipt frames retain positive witness, eye and projected flash margins")


def dispatch(gross, back, cover, one_lost, rated_heat):
    """Charge five alternative steering allocations against the same mission.

    The steering study reports separate positive local work and excess
    unsigned reference transport in its intact case. For contingencies it
    publishes debit and loss, an invertible pair at the specified efficiency.
    """
    d = {r["quantity"]: float(r["value"]) for r in probe("drive/sizing")}
    eta = 1-loss
    shoes = metrics["pod_power"]*TW
    total = bank["sound"]
    candidates = [("intact", d["extra_electric_debit"]*PJ, d["extra_converter_heat"]*TJ,
                   d["bound_pad_force"], d["bound_intake"], d["bound_throughput"]*PW,
                   d["bound_peak_loss"]*TW)]
    for row in probe("drive/reserve"):
        r = {k: float(v) for k, v in row.items() if k != "isolated"}
        candidates.append((row["isolated"], r["extra_debit_vs_J11_PJ"]*PJ, r["extra_heat_vs_J11_TJ"]*TJ,
                           r["upper_pad_GN"], r["upper_flux_GW_m2"], r["upper_PW"]*PW, r["upper_heat_TW"]*TW))
    check(len(candidates) == 5 and len({r[0] for r in candidates}) == 5,
          "An intact allocation and four distinct single-pad isolation schedules were supplied")
    worst_heat = worst_debit = worst_rate = worst_waste = worst_load = worst_flux = 0.
    for name, added, heat, force, flux, rate, waste in candidates:
        transport = added-heat
        cycle = (heat-transport*(1/eta-1))/(1/eta-eta)
        if name == "intact":
            check(abs(transport-d["extra_unsigned_reference"]*PJ) < 100 and
                  abs(cycle-d["extra_each_way"]*PJ) < 100,
                  "Distributed heat and charge invert to the independently reported work in each direction")
            transport = d["extra_unsigned_reference"]*PJ
            cycle = d["extra_each_way"]*PJ
            nominal = (gross+transport+cycle, back+cycle)
        positive, negative = gross+transport+cycle, back+cycle
        bill, conversion = deposit(positive, negative, loss)
        transient = conversion+cover+one_lost
        bus = rate+shoes
        handling = waste+loss*shoes
        if not (min(transport, cycle) >= 0 and positive/eta < store and transient < total and
                bus < CARRIER_PEAK and handling < rated_heat and force <= 259.2 and flux <= 5.):
            raise ArithmeticError("Steering isolation failed on "+name)
        worst_heat = max(worst_heat, transient)
        worst_debit = max(worst_debit, bill)
        worst_rate = max(worst_rate, bus)
        worst_waste = max(worst_waste, handling)
        worst_load = max(worst_load, force)
        worst_flux = max(worst_flux, flux)
        key = "branch_"+name.replace("-", "_minus_").replace("+", "_plus_").lower()
        for quantity, suffix, value, unit in [
            ("branch cycle each way", "cycle", cycle/PJ, "PJ"),
            ("extra reference", "reference", transport/PJ, "PJ"),
            ("whole debit", "debit", bill/PJ, "PJ"),
            ("whole heat with a spar off", "heat", transient/TJ, "TJ"),
            ("gross rate with four shoes", "bus", bus/PW, "PW"),
            ("peak loss with four shoes", "loss", handling/TW, "TW")
        ]:
            record("J11", name+" "+quantity, key+"_"+suffix, value, unit)
        for label, value, unit, cap, why in [
            ("gross electrical draw", positive/eta/PJ, "PJ", store/PJ, "Before any recovered charge"),
            ("net debit", bill/PJ, "PJ", store/PJ, "Reversible branches plus unsigned reference transport"),
            ("heat and one spar out", transient/TJ, "TJ", total/TJ, "Steering and cooling each lose one channel at most"),
            ("peak throughput", bus/PW, "PW", CARRIER_PEAK/PW, "Includes simultaneous launch shoe rating"),
            ("instantaneous converter heat", handling/TW, "TW", rated_heat/TW, "Includes simultaneous launch shoe rating"),
            ("largest steering pad", force, "GN", 259.2, "Active area times 5 MN per square metre"),
            ("highest local power density", flux, "GW/m²", 5., "Distributed site bound")
        ]:
            trial("J11", "Steering "+name+" "+label, value, unit, cap, why)
    for name, key, value, unit in [
        ("Highest resolved drive torque at the knots", "drive_torque", d["peak_torque"], "N m"),
        ("Largest resolved force at the knots", "drive_force", d["force_peak"], "TN"),
        ("First positive forward component", "drive_forward", d["first_forward_component"], "s"),
        ("First positive translation power", "drive_positive", d["first_positive_translation_work"], "s"),
        ("Maximum nominal pad force", "pad_force", d["peak_pad"], "GN"),
        ("Single pad peak heat", "local_pad", d["peak_pad_heat"], "GW"),
        ("Hottest pad quarter-second bridge", "pad_bridge", d["pad_quarter_second_bridge"], "t"),
        ("Hottest pad total heat", "pad_heat", d["hottest_pad"], "TJ"),
        ("Whole steering loss already included", "pads", d["four_pad_heat"], "TJ"),
        ("Nominal electrical increment", "branch_cost", d["extra_electric_debit"], "PJ"),
        ("Nominal thermal increment", "branch_heat", d["extra_converter_heat"], "TJ"),
        ("Largest debit among steering contingencies", "outage_cost", worst_debit/PJ, "PJ"),
        ("Largest heat with one spar off across contingencies", "outage_heat", worst_heat/TJ, "TJ"),
        ("Largest instantaneous contingency bound", "outage_rate", worst_rate/PW, "PW"),
        ("Largest contingency loss rate", "outage_loss", worst_waste/TW, "TW"),
        ("Largest contingency load", "outage_pad", worst_load, "GN"),
        ("Largest contingency flux", "outage_flux", worst_flux, "GW/m²")
    ]:
        record("J11", name, key, value, unit)
    check(worst_heat < total and worst_rate < CARRIER_PEAK and worst_waste < rated_heat,
          "The spare replaces each shoulder separately with one cool spar lost, including shoe power")
    trial("J11", "Sever the hottest pad return after a quarter second", d["hottest_pad"]*1000, "GJ",
          d["peak_pad_heat"]*.25, "Only a 250 ms local bridge, no transfer to the ship bank")
    for r in probe("drive/faults"):
        trial("J11", "Hardware allocation, "+r["case"],
              max(float(r[x]) for x in ("peak_axial_MN_m2", "peak_pad_MN_m2", "peak_flux_GW_m2"))/5,
              "rated share", 1., "Largest sampled ratio of applied load or local power to rating")
    return nominal, d


def carrier(flights, rotors):
    lighter_shoes()
    e = integrate(.025, True)
    coarse = integrate(.05)
    check(abs(e["peak"]/coarse["peak"]-1) < .002 and abs(e["turn_plus"]/coarse["turn_plus"]-1) < .0001,
          "Halving the integration step changes peak electrical draw by under 0.2% and turn work by under 0.01%")
    check(abs(e["plus"]-e["minus"]-dry*(dot(v3, v3)-dot(v0, v0))/2) < 1000,
          "Kinetic increments telescope to the analytic change within 1 kJ")
    peak_head, cycles = rotors
    salvo, returned = flights["needle"]
    # Gross and regenerative charges across all six yaw bearings. With phased
    # identical frequency they return within one swing of what they draw.
    slew = cycles*peak_head
    # One-way margin to handle mass before departure and independent lighters.
    # Ship accepts the initial release. Each detached lighter pays for later trim.
    # The unspent part of this allowance is ignored in the residual lower bound.
    pods = count["pod"]*mass["pod"]
    allowance = 100*TJ
    payload_bound = 3*.5*(mass["sound"]-dry)*(.5*hypot(length, width, height)*e["max_omega"])**2
    pod_bound = pods*(.5*235**2+235*(191+1800*.08+bound(267, 275)))
    check(payload_bound+pod_bound < allowance, "Allowance covers three payload spin-ups and all sixteen launcher kicks")
    gross = (e["plus"]+e["turn_plus"]+e["upper"]+e["tide"]+e["recoil"]+salvo+slew+allowance)
    back = e["minus"]+e["turn_minus"]+returned+slew-peak_head
    cover = (shield_end-shield_start)*field_heat
    cold = metrics["cool"]*GW
    damaged = metrics["damaged"]*GW
    twice = metrics["two_spars"]*GW
    rated_heat = 9*TW
    # The independent allocation solver uses these common-converter
    # subtotals as its starting point. Do not add the pads recursively.
    common_debit, common_heat = deposit(gross, back, loss)
    common_rate = e["peak"]+metrics["head_peak"]*TW/(1-loss)
    common_ceiling = unsampled_bound(metrics["head_peak"]*TW)
    common_sum = common_heat+cover+307*max(0., idle+external_heat-cold)
    for name, key, value, unit_name in [
        ("Common converter gross before steering", "gross", gross/PJ, "PJ"),
        ("Common converter return before steering", "regen", back/PJ, "PJ"),
        ("Common converter debit before steering", "common_cost", common_debit/PJ, "PJ"),
        ("Common converter plus service heat before steering", "combined", common_sum/TJ, "TJ"),
        ("Common converter sample with bearing drives", "common_rate", common_rate/PW, "PW"),
        ("Common converter analytic bound", "common_bound", common_ceiling/PW, "PW")
    ]:
        record("J11", name, key, value, unit_name)
    (gross, back), drive = dispatch(gross, back, cover, 307*max(0., idle+external_heat-damaged), rated_heat)
    spending, heat = deposit(gross, back, loss)
    check(abs((spending-common_debit)/PJ-metrics["branch_cost"]) < 1e-10 and
          abs((heat-common_heat)/TJ-metrics["branch_heat"]) < 1e-9,
          "Independent steering power and thermal additions are charged exactly once")
    # No credit for unused steady-state rejection before heat arrives.
    full_heat = heat+cover+307*max(0, idle+external_heat-cold)
    one_lost = heat+cover+307*max(0, idle+external_heat-damaged)
    two_lost = heat+cover+307*max(0, idle+external_heat-twice)
    thrust = norm(mul(dry, sub(v3, v0)))
    pulse_peak = drive["total_peak_electric"]*PW
    thermal_peak = drive["total_peak_thermal"]*TW
    analytic = metrics["branch_intact_bus"]*PW
    thermal_ceiling = metrics["branch_intact_loss"]*TW
    check(abs(drive["peak_torque"]/e["max_torque"]-1) < .01 and abs(drive["force_peak"]*1e12/e["max_force"]-1) < .01,
          "Resolved force and torque at the knots agree with the independent 25 ms replay within one percent")
    fwd, up, *_ = attitude(307)
    tag = combination((4114, fwd), (121, up), (510, cross(fwd, up)), (1, sub(p3, MOUTH)))
    depth = -dot(tag, COLD)
    offset = norm(cross(tag, COLD))
    force = e["max_force"]
    launch_peak = metrics["needle_group_peak"]*TW
    # Test a recovery failure without quietly converting energy into nothing.
    lo, hi = 0., .1
    for _ in range(60):
        mid = (lo+hi)/2
        if deposit(gross, back, mid)[1]+full_heat-heat < bank["sound"]:
            lo = mid
        else:
            hi = mid
    for name, key, value, units in [
        ("Dry hull", "dry", dry/Mt, "Mt"),
        ("Additional material if one Gannet remains", "remain", mass["needle"]/1000, "t"),
        ("Trim either way at one part per million", "trim", dry*1e-6/1000, "t"),
        ("Roll moment of inertia", "Ix", I[0], "kg m²"),
        ("Yaw moment of inertia", "Iy", I[1], "kg m²"),
        ("Pitch moment of inertia", "Iz", I[2], "kg m²"),
        ("Change in translational energy", "delta", (e["plus"]-e["minus"])/PJ, "PJ"),
        ("Positive translation", "positive", e["plus"]/PJ, "PJ"),
        ("Regenerative translation", "negative", e["minus"]/PJ, "PJ"),
        ("Rotational input", "turn_plus", e["turn_plus"]/PJ, "PJ"),
        ("Rotational braking", "turn_minus", e["turn_minus"]/PJ, "PJ"),
        ("Peak rotational energy", "rotation", e["peak_spin"]/PJ, "PJ"),
        ("Largest body angular speed", "angular", e["max_omega"], "rad/s"),
        ("Translation peak force", "force", force/1e12, "TN"),
        ("Translation peak acceleration", "accel", force/dry, "m/s²"),
        ("Body peak torque", "torque", e["max_torque"], "N m"),
        ("Vector impulse magnitude", "impulse", thrust, "N s"),
        ("Path-integrated impulse magnitude", "total_j", e["j"], "N s"),
        ("Angular impulse variation", "total_ang", e["ang"], "N m s"),
        ("Photon drive equivalent", "photons", thrust*c, "J"),
        ("24 PJ equivalent lost mass", "light_mass", store/c**2, "kg"),
        ("Upper rest-energy debit including full rated services", "trim_energy", (store+307*rated/plant_eta)/c**2, "kg"),
        ("Edda mass", "edda", planet_mass, "kg"),
        ("Edda gravitational parameter", "mu", mu, "m³/s²"),
        ("Edda rotational inertia model", "planet_I", planet_I, "kg m²"),
        ("Orbital frequency", "orbit", n, "rad/s"),
        ("Circular port speed", "speed", norm(V0)/1000, "km/s"),
        ("Orbital inclination", "inclination", degrees(acos(dot(unit(cross(r0, V0)), pole))), "deg"),
        ("Planet centre one way", "edda_latency", R/c, "s"),
        ("Residual lever speed in powered turn", "match", e["mismatch"], "m/s"),
        ("Signed moving-reference work", "signed", e["signed"]/TJ, "TJ"),
        ("Unsigned reference allowance", "reference", e["upper"]/TJ, "TJ"),
        ("Additional tidal work", "tides", e["tide"]/TJ, "TJ"),
        ("Planet quadratic recoil bound", "recoil", e["recoil"], "J"),
        ("Upper planet translation kick", "dv_planet", e["j"]/planet_mass, "m/s"),
        ("Upper planet spin change", "dw_planet", ((R+2e5)*e["j"]+e["ang"])/planet_I, "rad/s"),
        ("Angular misalignment at latch", "nose_error", degrees(acos(dot(attitude(307)[0], COLD))), "deg"),
        ("First latch centre distance", "distance", norm(sub(MOUTH, p3))/1000, "km"),
        ("Tag plane distance upstream of mouth", "tag", depth, "m"),
        ("Lateral offset of dry tab", "tag_radius", offset, "m"),
        ("Clearance inside the 780 m acceptance ring", "tab_gap", 780-offset, "m"),
        ("72 h delivered storage", "charge", charge_power*charge_eta*charge_time/PJ, "PJ"),
        ("Specific energy at 24 PJ", "density", store/bays["sound", 8]/1e6, "MJ/kg"),
        ("Average 28 s power at minimum translational work", "avg", (e["plus"]-e["minus"])/28/TW, "TW"),
        ("Continuous plant in 28 seconds", "only_plant", 28*rated/TJ, "TJ"),
        ("Departure and attached mass allowance", "extra", allowance/TJ, "TJ"),
        ("Allowable pod release envelope", "pod_cost", pod_bound/TJ, "TJ"),
        ("Three attached payload spin-ups", "attachment", payload_bound/TJ, "TJ"),
        ("Installed input before losses", "installed_gross", gross/PJ, "PJ"),
        ("Installed return before losses", "installed_brake", back/PJ, "PJ"),
        ("Debit after both directions", "debit", spending/PJ, "PJ"),
        ("Unspent charge lower bound", "residual", (store-spending)/PJ, "PJ"),
        ("Sampled steering throughput including projector slew", "peak", pulse_peak/PW, "PW"),
        ("Continuous throughput bound with four simultaneous shoes", "analytic", analytic/PW, "PW"),
        ("Common converter peak clock", "peak_time", e["peak_t"], "s"),
        ("Converter and return heat", "waste", heat/TJ, "TJ"),
        ("Six-root transient heat", "cover", cover/TJ, "TJ"),
        ("Installed pulse and service heat", "installed_heat", full_heat/TJ, "TJ"),
        ("One spar isolated from T+0", "hurt", one_lost/TJ, "TJ"),
        ("Two spars isolated from T+0", "hurt_twice", two_lost/TJ, "TJ"),
        ("Thermal margin when intact", "margin", (bank["sound"]-full_heat)/TJ, "TJ"),
        ("Largest loss fraction by integrated heat", "threshold", lo, "fraction"),
        ("Largest loss fraction by instantaneous heat bound", "rate_threshold",
         rated_heat/(rated_heat+analytic*(1-loss)), "fraction"),
        ("Minimum return path operating", "recovery", 1-(bank["sound"]-full_heat)/back/(1-loss), "fraction"),
        ("Sampled converter heating on the installed drive", "peak_heat", thermal_peak/TW, "TW"),
        ("Continuous heating bound including all shoes", "bound_heat", thermal_ceiling/TW, "TW"),
        ("Sampled bulk heating rate", "Kdot", thermal_peak/(bays["sound", 9]*active*cp), "K/s"),
        ("Throughput demanded of storage mass", "spec_peak", pulse_peak/bays["sound", 8]/1e6, "MW/kg"),
        ("Quarter second bridge at continuous bound", "bridge", .25*thermal_ceiling/TJ, "TJ"),
        ("Minimum coverage of active buffer", "available", full_heat/bank["sound"], "fraction"),
        ("One spar idle rejection margin", "after_spar", (damaged-idle-external_heat)/GW, "GW")
    ]:
        record("J11", name, key, value, units)
    for label, x, units, cap, why in [
        ("Single pulse store", gross/((1-loss)*PJ), "PJ", store/PJ, "No braking credit needed for capacity"),
        ("Continuous supply for turn", metrics["delta"]*1000, "TJ", metrics["only_plant"], "Ignore peak shape for this test"),
        ("A second full reactor for turn", metrics["delta"]*1000, "TJ", metrics["double_energy"], "Both run flat out"),
        ("Continuous services and all six roots", (baseline+field_power)/TW, "TW", rated/TW, "Independent of the impulse path"),
        ("Peak bus with all bearing drives", pulse_peak/PW, "PW", CARRIER_PEAK/PW, "25 ms turn step and one-sided knots"),
        ("Peak thermal handling", thermal_peak/TW, "TW", rated_heat/TW, "Distributed heat delivery is an assumption"),
        ("Continuous analytic rate envelope", analytic/PW, "PW", CARRIER_PEAK/PW, "No dependence on sampled peak"),
        ("Continuous thermal envelope", thermal_ceiling/TW, "TW", rated_heat/TW, "Includes four overlapping launch shoes"),
        ("Put the tab 200 m further outboard", offset+200, "m", 780., "Ordinary alignment still matters"),
        ("One cold bank inaccessible", full_heat/TJ, "TJ", .75*bank["sound"]/TJ, "75 percent of otherwise active mass"),
        ("One spar isolated for 307 s", one_lost/TJ, "TJ", bank["sound"]/TJ, "No material detached"),
        ("Two spars isolated for 307 s", two_lost/TJ, "TJ", bank["sound"]/TJ, "Twice the largest single loss"),
        ("Sail completely dark until latch", (heat+cover+307*(idle+external_heat))/TJ, "TJ", bank["sound"]/TJ, "Start with a cold bank"),
        ("One spare ship for power", full_heat/TJ, "TJ", bank["sound"]/TJ, "Extra energy does not cool the first ship"),
        ("Carrier and Edda badly matched", (spending+250*e["j"]/(1-loss))/PJ, "PJ", store/PJ, "250 m/s adverse extra mismatch along the impulse path"),
        ("Initial Gannet release plus chase and steering heads", (launch_peak+metrics["head_peak"]*TW/(1-loss))/TW,
         "TW", 100., "Includes movement of parent, attitude and frame allowances"),
        ("Carrier retains one fighter at the dry check", mass["needle"]/1000, "t", dry*1e-9, "Prior to capture a mass error of 60 t is too large"),
    ]:
        trial("J11", label, x, units, cap, why)
    sweep = [["one_way_loss_pct", "energy_PJ", "charge_left_PJ", "converter_TJ", "total_TJ", "one_spar_TJ",
              "fits_intact", "fits_one_spar", "two_spars_TJ", "upper_throughput_PW", "upper_loss_TW", "fits_both_rate_limits"]]
    for i in range(101):
        f = i/10000
        cost, q = deposit(gross, back, f)
        normal, partial = full_heat+q-heat, one_lost+q-heat
        rate = analytic*(1-loss)/(1-f)
        sweep.append([i/100, cost/PJ, (store-cost)/PJ, q/TJ, normal/TJ, partial/TJ,
                      int(normal < bank["sound"]), int(partial < bank["sound"]), (two_lost+q-heat)/TJ,
                      rate/PW, rate*f/TW, int(rate <= CARRIER_PEAK and rate*f <= rated_heat)])
        if i in [30, 35, 40, 45, 50, 100]:
            trial("J11", f"{i/100:.2f}% one-way loss", normal/TJ, "TJ", bank["sound"]/TJ, "All brake paths operating")
    for r in [1., .98, .95, 0.]:
        q = deposit(gross, back, loss, r)[1]+full_heat-heat
        trial("J11", f"{100*r:g}% of braking work reaches converter", q/TJ, "TJ", bank["sound"]/TJ, "Balance becomes heat on board")
    for extra in (.0005, .001, .005):
        f = 1-(1-loss)*(1-extra)
        q = deposit(gross, back, f)[1]+full_heat-heat
        trial("J11", f"Additional {extra*100:g}% distribution loss each way", q/TJ, "TJ", bank["sound"]/TJ,
              "Extra serial stage beyond the stipulated end-to-end efficiency")
    for label, term in [("merge and tip", (metrics["needle_merge"]+metrics["needle_tip"])*TJ),
                        ("steering", metrics["branch_intact_cycle"]*PJ),
                        ("Gannet chase", (metrics["needle_in"]-metrics["needle_merge"]-metrics["needle_tip"])*TJ)]:
        trial("J11", "Sever the "+label+" recovery path", (full_heat+term*(1-loss))/TJ, "TJ", bank["sound"]/TJ,
              "Heat stays aboard while every other return works")
    output("loss", sweep)
    check(0 < spending < store < charge_time*charge_power*charge_eta, "The three-day electrical dock feed fills the pulse store")
    check(gross/(1-loss) < store and pulse_peak < analytic < CARRIER_PEAK, "The turn fits both the 24 PJ store and 3 PW bus")
    check(full_heat <= one_lost < bank["sound"] and thermal_ceiling < rated_heat,
          "The active heat bank retains a finite margin after isolating the worst spar")
    check(dry == mass["ark"]*count["ark"] and mass["needle"] > dry/1e6,
          "Dry registered frame is one booked batch and one fighter exceeds trim")


def when(j, x):
    low, high = 322., 334.
    for _ in range(55):
        t = (low+high)/2
        if ark(t, j)[0] < x:
            low = t
        else:
            high = t
    return high


def crossing():
    d = dimensions
    length_ark, outer, half_gate = d["ark_half_length"]*1000, d["ark_outer"]*1000, d["gate_half_length"]*1000
    inner = d["gate_inner"]*1000
    radius_ark = hypot(length_ark, outer)
    domain = 1900.
    tidal_spec = .0001
    pressure = .05*g
    spin = .021
    wall = spin*spin*outer
    radial = [hypot(y-GATE[1], z-GATE[2]) for _, y, z in ARKS]
    # The baffles slide along the six parallel axial slots in each cassette.
    # Account for full registered rectangles, including their tapered voids.
    # The material loading is an explicit production assumption.
    widths = [508., 1020., 1528., 2031., 2541., 3049.]
    loading = 4.   # kg per projected square metre of bounding rectangle
    plates = [(loading*1969.*width, 12730-(j+.5)*1944,
               322.81+.056*j-(318.26+.024*(k%6)+.088*j))
              for k in range(24) for j, width in enumerate(widths)]
    panel_mass = sum(m for m, _, _ in plates)
    # Max derivative of smoothstep is 3/2. Max |s' s''| is 2 sqrt(3).
    outward = sum(.5*m*(1.5*r/dt)**2 for m, r, dt in plates)
    outward_rate = sum(2*sqrt(3)*m*r*r/dt**3 for m, r, dt in plates)/(1-loss)
    panel_v = max(1.5*r/dt for _, r, dt in plates)
    panel_a = max(6*r/dt**2 for _, r, dt in plates)
    panel_force = max(m*6*r/dt**2 for m, r, dt in plates)
    panel_cost, panel_heat = deposit(outward, outward, loss)
    parked = d["slat_checked"]
    lateral = 1000*d["slat_inner"]-max(radial)-domain
    baffle_face = 1000*d["slat_front"]
    ahead = GATE[0]-baffle_face-domain-1000*d["slat_leading_ark_x"]
    separation = 1000*d["slat_rear"]-half_gate
    lamp_margin = 1000*(d["slat_inner"]-d["lamp_radius"])
    check(d["slat_count"] == len(plates) and parked >= 322.81+.056*5 and
          abs(ark(parked, 0)[0]-1000*d["slat_leading_ark_x"]) < .03 and
          min(separation, ahead, lateral, d["slat_layer_gap"], d["slat_sector_margin"]) > 0,
          "All 144 optical leaves park clear before the first translated passenger region arrives")
    check(d["lamp_front_gap"] > 0 and lamp_margin > 0 and d["lamp_depth"] < d["slat_rear"],
          "Each of the eight field lights lies ahead of the tower face and behind the parked baffles")
    min_lateral = min(hypot(ARKS[i][1]-ARKS[j][1], ARKS[i][2]-ARKS[j][2]) for i in range(3) for j in range(i))
    tails = []
    gaps = []
    rows = [["berth", "axis_distance_m", "domain_radius_m", "clearance_m", "nose_at_near_face_s",
             "centre_at_plane_s", "tail_at_plane_s", "tail_speed_m_s", "tail_clear_of_far_face_s",
             "energy_through_plane_PJ", "coordinate_peak_m_s2", "nose_at_baffles_s", "field_at_baffles_s"]]
    for j in range(3):
        a = when(j, GATE[0]-half_gate-length_ark)
        b = when(j, GATE[0])
        tail = when(j, GATE[0]+length_ark)
        u = ark(tail, j)[1]
        far = when(j, GATE[0]+length_ark+half_gate)
        gaps.append(inner-radial[j]-domain)
        gain = .5*mass["ark"]*(u*u-208**2)
        tails.append(gain)
        rows.append([j+1, radial[j], domain, gaps[-1], a, b, tail, u, far, gain/PJ, ark(322, j)[2],
                     when(j, GATE[0]-baffle_face-length_ark), when(j, GATE[0]-baffle_face-domain)])
        check(far < 332, f"Berth {j+1} clears the full gate by 332 s")
    output("berths", rows)
    # A top-envelope exercise. Keep paying to accelerate the entire train until
    # T=332, even after parts of it would be in the other station's custody.
    v = ark(332, 0)[1]
    gain = .5*dry*(v*v-208**2)
    j_total = dry*(v-208)
    force = sum(mass["ark"]*ark(322, j)[2] for j in range(3))
    v_match = bound(318, 332)
    margin = v_match*j_total+recoil(j_total)
    # Upper tidal proxy even if the gate and all slots were 200 km from origin.
    margin += dry*tidal*2e5*14*(v+v_match)
    drive = (gain+margin)/(1-loss)
    mech = dry*386*v
    gate_peak = (mech+force*v_match)/(1-loss)
    heat = drive*loss
    held = (metrics["held_work"]*PJ+metrics["held_frame"]*TJ)/(1-loss)
    reverse = .5*dry*dot(v3, v3)+store  # Even an untouched store would fit.
    # An auxiliary budget reserved against the optical receiver, cooling, and
    # untracked post-fracture motion. The story stipulates the opening is paired.
    aux = 10*PJ
    total = drive+held+aux
    # Hold a separate control margin. Auxiliary energy mostly returns to the
    # matched endpoint. Its local loss must also fit, never silently discarded.
    hot = heat+loss*(reverse+held)+.10*aux
    # No credit for recovered leaf kinetic energy in supply sizing.
    # Reserve independent control draw over the interval 212..332. The
    # carrier return has its own path and does not backfeed the passenger bus.
    controls = (aux-outward/(1-loss))/120
    early = (force*(max(ark(parked, j)[1] for j in range(3))+v_match))/(1-loss)
    opening_rate = early+outward_rate+controls
    system_rate = max(opening_rate, gate_peak+controls)
    delivered = 1.90*TW*charge_eta*charge_time
    arrival = .5*dry*(v*v-1597**2)
    # Shot 46 is at the other end of a cut. The two ports have distinct
    # local clocks. Use a 6.5 s matched approach at Sirius before that shot.
    # Constant deceleration is the limiting idealisation, as in the outbound
    # stroke. It does not obtain this energy from the source's charge.
    arrival_time = 6.5
    arrival_a = (v-1597)/arrival_time
    arrival_peak = dry*v*arrival_a
    receive = [(-550.,171.,-771.), (-2280.,-1260.,2330.), (-4010.,3084.,-3801.)]
    receive_rim = inner-max(hypot(y,z) for _,y,z in receive)-domain
    receive_pair = min(norm(sub(p, q)) for i,p in enumerate(receive) for q in receive[:i])-2*domain
    receive_lateral = min(hypot(p[1]-q[1], p[2]-q[2])
                          for i,p in enumerate(receive) for q in receive[:i])-2*domain
    # The gate is assigned the same local limits as the emitters on the ship.
    # Available gross area is a required allocation, not a measured footprint.
    terminal_area = max(force/5e6, system_rate/5e9)/.90
    center_gradient = tidal_spec*radius_ark
    differential = center_gradient+wall
    for name, key, value, unit_name in [
        ("Common coordinate acceleration", "gravity", 386/g, "g"),
        ("Peak including berth spacing", "berth_accel", ark(322, 2)[2], "m/s²"),
        ("Peak coordinate ratio", "real_peak", ark(322, 2)[2]/g, "g"),
        ("Ark swept transverse radius", "extreme", outer, "m"),
        ("Ark bounding sphere", "bound", radius_ark, "m"),
        ("Domain radius", "region", domain, "m"),
        ("Minimum inner radius of gate", "opening", inner, "m"),
        ("Closest approach to gate material", "gap", min(gaps), "m"),
        ("Moving baffle mass at four kg per square metre", "leaf_mass", panel_mass/Mt, "Mt"),
        ("Baffle maximum speed", "leaf_speed", panel_v, "m/s"),
        ("Baffle maximum coordinate acceleration", "leaf_accel", panel_a, "m/s²"),
        ("Largest radial load on a single baffle", "leaf_force", panel_force/1e9, "GN"),
        ("Baffle positive and negative work each", "leaf_work", outward/PJ, "PJ"),
        ("Reserved baffle supply before return", "leaf_supply", outward/(1-loss)/PJ, "PJ"),
        ("Baffle net debit", "leaf_cost", panel_cost/TJ, "TJ"),
        ("Baffle heating already in auxiliary allowance", "leaf_heat", panel_heat/TJ, "TJ"),
        ("Baffle aggregate absolute electrical rate", "leaf_rate", outward_rate/PW, "PW"),
        ("Control rate left from the same allocation", "controls", controls/TW, "TW"),
        ("Pulse plus baffles at opening", "opening_rate", opening_rate/PW, "PW"),
        ("Staged rate ceiling including controls", "system_rate", system_rate/PW, "PW"),
        ("Minimum axial margin at checked parking time", "leaf_ahead", ahead, "m"),
        ("Minimum parked radial margin to translation cells", "leaf_gap", lateral, "m"),
        ("Opening lead before first translated region", "leaf_lead", rows[1][-1]-parked, "s"),
        ("Gap from rear baffle plane to first station metal", "leaf_standoff", separation, "m"),
        ("Axial gap between moving layers", "leaf_layer", d["slat_layer_gap"], "m"),
        ("Minimum sector half-gap normal to fold", "leaf_wedge", d["slat_sector_margin"]*1000, "mm"),
        ("Parked radial light clearance", "lamp_gap", lamp_margin, "m"),
        ("Projected light clearance ahead of tower", "lamp_face", d["lamp_front_gap"], "m"),
        ("Minimum distance between domain surfaces", "domain_gap", min_lateral-2*domain, "m"),
        ("Residual acceleration from gradient", "gradient", center_gradient, "m/s²"),
        ("Residual acceleration from main hull spin", "spin", wall, "m/s²"),
        ("Worst combined surface load", "wet", differential, "m/s²"),
        ("Worst surface load in g", "wet_g", differential/g, "g"),
        ("Tolerated effective gradient at present spin", "grad_limit", (pressure-wall)/radius_ark, "1/s²"),
        ("Tolerated spin at specified gradient", "spin_limit", sqrt((pressure-center_gradient)/outer), "rad/s"),
        ("Maximum first-to-last tidal difference", "tip_difference", 2*center_gradient, "m/s²"),
        ("Maximum centring error for nominal domain", "axis_error", domain-radius_ark, "m"),
        ("Peak speed at common end", "exit", v, "m/s"),
        ("Through each trailing end", "pass_energy", sum(tails)/PJ, "PJ"),
        ("Through common 332 s stop", "all_energy", gain/PJ, "PJ"),
        ("Station impulse", "ark_impulse", j_total, "N s"),
        ("Momentum-alone free station drift", "free_gate", j_total/mass["gate"], "m/s"),
        ("Station peak force", "ark_force", force/1e12, "TN"),
        ("Planet recoil for passenger stroke", "gate_recoil", recoil(j_total), "J"),
        ("Maximum opposed frame speed", "gate_frame", v_match, "m/s"),
        ("Passenger reaction and tides", "ark_margin", margin/PJ, "PJ"),
        ("Peak common mechanical rate", "ark_power", mech/PW, "PW"),
        ("Upper pulse rate including motion correction", "ark_peak", gate_peak/PW, "PW"),
        ("Translation electrical draw", "ark_draw", drive/PJ, "PJ"),
        ("Abnormal quarantine-loop work", "held_draw", held/PJ, "PJ"),
        ("Auxiliary field reserve", "aux", aux/PJ, "PJ"),
        ("Full departure envelope", "gate_cost", total/PJ, "PJ"),
        ("24 PJ store and frame braking upper bound", "ballast", reverse/PJ, "PJ"),
        ("Gate input capacity 72 h", "gate_charge", delivered/PJ, "PJ"),
        ("Gate store density", "gate_density", GATE_STORE/bays["gate", 8]/1e6, "MJ/kg"),
        ("Gate active thermal capacity", "gate_sink", bank["gate"]/PJ, "PJ"),
        ("Departure heat bound", "gate_heat", hot/PJ, "PJ"),
        ("Arrival-side braking", "arrival", arrival/PJ, "PJ"),
        ("Arrival-side recovered", "arrival_kept", arrival*(1-loss)/PJ, "PJ"),
        ("Arrival-side brake heat", "arrival_hot", arrival*loss/PJ, "PJ"),
        ("Receiver approach duration", "arrival_duration", arrival_time, "s"),
        ("Receiver approach coordinate deceleration", "arrival_a", arrival_a, "m/s²"),
        ("Receiver approach affected length", "arrival_distance", (v+1597)*arrival_time/2, "m"),
        ("Receiver peak regenerative power", "arrival_peak", arrival_peak/PW, "PW"),
        ("Receiver physical rim margin", "arrival_rim", receive_rim, "m"),
        ("Receiver separation with longitudinal stagger", "arrival_pair", receive_pair, "m"),
        ("Receiver separation without stagger", "arrival_lateral", receive_lateral, "m"),
        ("Gross gate conversion footprint required", "terminal_area", terminal_area/1e6, "km²"),
        ("Peak electrical heat transfer at departure", "gate_heat_rate", gate_peak*loss/TW, "TW")
    ]:
        record("J11", name, key, value, unit_name)
    for name, x, label, upper, why in [
        ("Main pressure cells", differential, "m/s²", pressure, "Rigid spin plus residual common-field gradient"),
        ("Double the gradient", 2*center_gradient+wall, "m/s²", pressure, "Same spin"),
        ("Spin the occupied ring at 0.03 rad/s", center_gradient+.03**2*outer, "m/s²", pressure, "Service rotations must be unoccupied"),
        ("Use a 1.6 km translation region", radius_ark, "m", 1600, "Tip can be outside the field"),
        ("Use the specified region", radius_ark, "m", domain, "Envelope holds at every rotation"),
        ("Grow all regions to 2.1 km", max(radial)+2100, "m", inner, "Geometric safety can no longer be certified"),
        ("Two pressure regions touch", 2*domain, "m", min_lateral, "Passing means separated even at equal longitudinal pose"),
        ("Hold station without an external impulse partner", j_total/mass["gate"], "m/s", .1, "Illustrative drift tolerance"),
        ("Pulse work including abnormal quarantine", total/PJ, "PJ", GATE_STORE/PJ, "Includes auxiliary allowance but no recovered carrier energy"),
        ("Parked aperture", max(radial)+domain, "m", d["slat_inner"]*1000, "Includes all baffle triangles"),
        ("Baffles at 10 kg per square metre", outward*10/loading/(1-loss)/PJ, "PJ", aux/PJ, "Entire auxiliary charge, no braking credit"),
        ("Baffles without braking recovery", (panel_heat+outward*(1-loss))/PJ, "PJ", .1*aux/PJ, "No other controls using the thermal reserve"),
        ("Passenger pulse plus controls", system_rate/PW, "PW", GATE_PEAK/PW, "Stage the baffle opening before passenger peak"),
        ("Quench an untouched store and carrier in 0.1 seconds", reverse/.1/PW, "PW", GATE_PEAK/PW, "Immediate capture does not require immediate stopping"),
        ("Quench over ten seconds after receipt", reverse/10/PW, "PW", GATE_PEAK/PW, "An independent matched sink and a flat transfer are required"),
        ("Dump the remaining carrier allocation at capture", metrics["residual"], "PJ", bank["gate"]/PJ, "Even if the whole gate bank were free"),
        ("Deliver same electrical pulse through a 60 PW terminal", gate_peak/PW, "PW", 60., "Increasing total stored energy alone fails"),
        ("Arrival braking into empty storage", arrival*(1-loss)/PJ, "PJ", 400., "Matched local endpoint references assumed"),
        ("Receiver brakes the three regions in one second", arrival/PW, "PW", GATE_PEAK/PW, "Even the average rate fails"),
        ("Receiver with a 6.5 second approach", arrival_peak/PW, "PW", GATE_PEAK/PW, "Invisible time at the cut to Sirius"),
        ("Receiver discards longitudinal stagger", 2*domain, "m", 2*domain+receive_lateral, "Measure centre separation in three dimensions"),
        ("Receiver keeps longitudinal stagger", 2*domain, "m", 2*domain+receive_pair, "All three have the same outgoing velocity"),
        ("Gate hardware allowance", terminal_area, "t", bays["gate", 4]/1000, "One tonne per square metre of gross footprint"),
        ("Additional 10 km/s uncompensated velocity from rest", .5*dry*1e8/PJ, "PJ", GATE_STORE/PJ, "Even before the passenger pulse"),
    ]:
        trial("J11", name, x, label, upper, why)
    check(0 < radius_ark < domain < inner-max(radial) and min_lateral > 2*domain, "Three rotating pressure envelopes fit without overlap")
    check(differential < pressure and 2*center_gradient+wall > pressure, "A doubled gradient fails the stipulated cell limit")
    check(panel_mass < bays["gate", 12] and panel_heat < .10*aux and controls > 0,
          "The reserved gate baffle mass, work and heating fit the existing allocation")
    check(receive_lateral < 0 < min(receive_pair, receive_rim) and arrival_a < 386 and arrival_peak < GATE_PEAK
          and arrival*loss < bank["gate"] and arrival*(1-loss) < 400*PJ,
          "The receiving stroke fits a second terminal and needs the longitudinal separation in shot 46")
    check(total < GATE_STORE < delivered and system_rate < GATE_PEAK and hot < bank["gate"], "Station pulse clears capacity, thermal bank and rate limits")


def generate():
    shadow()
    radiator()
    sunlight()
    cooling()
    rotors = bearing()
    optical()
    verify_paths()
    flights = fleet_flights()
    carrier(flights, rotors)
    crossing()
    # Drive/forces publishes signed work and absolute branch ratings. Remove
    # local braking from the latter to recover the simultaneous positive draw.
    rates = {}
    for r in probe("drive/forces"):
        t = float(r["second"])
        rates[t] = rates.get(t, 0.)+float(r["absolute_electrical_TW"])*TW
        rates[t] -= max(0., -float(r["local_work_TW"])*TW)/(1-loss)
    samples = []
    for t, w in sorted(rates.items()):
        p, v = coast(t)
        tide = dry*tidal*norm(p)*(norm(v)+norm(match(t,p))) if t >= 279 else 0.
        w += (metrics["head_peak"]*TW+tide)/(1-loss)
        samples.append([t, round(w/PW, 8)])
    check(abs(max(r[1] for r in samples)-metrics["peak"]) < 1e-6,
          "The 15 published force allocations recover the simultaneous positive draw at latch")
    output("results", [results[0]]+sorted(results[1:], key=lambda x: x[0]))
    output("alternatives", [tests[0]]+sorted(tests[1:], key=lambda x: x[0]))
    files["checks.txt"] = "".join("PASS  "+s+"\n" for s in verification)
    # A single HTML file. No external data fetches when opened from a download.
    chart = [[float(r["second"]), round(float(r["pulse_PW"]), 7)]
             for r in csv.DictReader(io.StringIO(files["turn.csv"])) if float(r["second"]) >= 260]
    keys = ("sound_bank threshold cover gross regen cool damaged idle_area fitted_low peak analytic "
            "installed_gross installed_brake installed_heat debit rate_threshold "
            "sweep strip growth pair foundry impact taper gate_face station bystander held_distance "
            "sep angle dark umbra shadow_time ring speed bound extreme opening ark_peak gate_cost "
            "gravity real_peak wet_g gate_sink gate_heat").split()
    packed = {
        "m": {k: round(metrics[k], 10) for k in keys},
        "chart": chart, "yaw50": dimensions["aft_narrow"],
        "points": samples, "dispatch": [
            [label]+[round(metrics["branch_"+key+"_"+suffix], 10) for suffix in ("cycle", "reference", "bus")]
            for label, key in [("All four active", "intact"), ("Aft −Z isolated", "aft_minus_z"),
                               ("Aft +Z isolated", "aft_plus_z"), ("Fore −Z isolated", "fore_minus_z"),
                               ("Fore +Z isolated", "fore_plus_z")]],
        "idle": (idle+external_heat)/GW, "g": g,
        "centres": [[z-GATE[2], y-GATE[1]] for _, y, z in ARKS]
    }
    source = (OUT/"bench.in").read_text(encoding="utf-8")
    source = source.replace("@@DATA@@", json.dumps(packed, separators=(",", ":")))
    for key in ("sep", "angle", "dark", "shadow_time"):
        fmt = ",.0f" if key == "dark" else ".2f"
        source = source.replace("@@"+key.upper()+"@@", format(metrics[key], fmt))
    files["Bench.html"] = source


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare without writing files")
    args = parser.parse_args()
    generate()
    for file, data in files.items():
        target = OUT / file
        if args.check:
            if not target.exists() or target.read_text(encoding="utf-8") != data:
                raise SystemExit(f"Stale or absent publication {target}")
        else:
            target.write_text(data, encoding="utf-8")
    print(f"{len(verification)} checks passed, {len(results)-1} measured or calculated values, {len(tests)-1} trials")
    print("Carrier %.3f PJ of 24, %.2f TJ of %.2f, peak %.3f PW" %
          (metrics["debit"], metrics["installed_heat"], metrics["sound_bank"], metrics["peak"]))
    print("Terminal %.3f PJ of 440, heat %.3f PJ of %.3f, peak %.3f PW" %
          (metrics["gate_cost"], metrics["gate_heat"], metrics["gate_sink"], metrics["system_rate"]))


if __name__ == "__main__":
    main()

