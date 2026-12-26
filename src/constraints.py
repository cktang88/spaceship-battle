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
from math import acos, asin, ceil, cos, degrees, hypot, pi, radians, sin, sqrt, tan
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
        ("Weir shoulders", "weir_cool", metrics["weir_low"]*flux/1000, "GW"),
        ("Thermal load during 72 h charge", "recharge", (idle+charge_heat+external_heat)/GW, "GW"),
        ("Heat left at the dock", "shore", added/GW, "GW"),
        ("Shortest nominal untethered charge at full service", "alone",
         store*(1/plant_eta-charge_eta)/(capacity-idle-external_heat)/charge_eta/3600, "h"),
        ("Extra thermal load with six roots", "field_waste", field_heat/GW, "GW"),
        ("Additional heat if all six roots active for full turn", "six", 28*field_heat/TJ, "TJ"),
        ("Loss of one spar in a full day at idle", "idle_deficit", (idle+external_heat-damaged)*86400/TJ, "TJ")
    ]:
        record("J08", name, key, value, label)
    trial("J08", "Broad faces alone", idle/GW, "GW", metrics["broad_low"]*flux/1000, "Even two sides mostly see the ship")
    trial("J08", "Broad and narrow faces without aft outlets", idle/GW, "GW", metrics["slats_low"]*flux/1000, "Same slats")
    trial("J08", "Three days of charging", metrics["recharge"], "GW", capacity/GW, "Only direct cold-sky views credited")
    trial("J08", "Three days charging from onboard plant", metrics["recharge"]+added/GW, "GW", capacity/GW, "Allow more time or shed load")
    trial("J08", "One spar lost, charging", metrics["recharge"], "GW", damaged/GW, "Fouling stays for the full charge")
    trial("J08", "Continuous six-root operation", (idle+field_heat+external_heat)/GW, "GW", capacity/GW, "Transient screens only")
    check(capacity > idle+charge_heat+external_heat, "All credited surfaces together support three-day charging")
    check(metrics["slats_low"]*1e6*flux < idle, "Removing the aft grilles defeats the idle-area claim")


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
    chord = 1000*hypot(.473-.256, .145-.079, .411-.337)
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


def bearing():
    d = dimensions
    # The fraction of 22 assigned to heads, and the cubic scaling law, are
    # design choices under challenge. Fixed heads never grow in this example.
    basic = .60*bays["sound", 22]
    shares = [x**3 for x in (1.72, 1.32, 1.2, .85)]
    moving = basic*sum(shares[:3])/sum(shares)
    aft = basic*shares[0]/sum(shares)
    foundry = bays["sound", 17]
    extra = moving*(sqrt(2)**3-1)
    linear = d["aft_keepout"]/d["aft_sweep"]
    # All moving mass at the widest rotating vertex overstates rotor work.
    yaw_speed = .35*.85
    peak_K = .5*moving*d["aft_radius"]**2*yaw_speed**2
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


def attitude(t):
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
    ledger = {}
    for hull, home, release, label in [("needle", "sound", 900., "Gannet"), ("razor", "judge", 628., "Vane")]:
        series = sorted((r for r in rows if r["hull"] == hull), key=lambda r: float(r["dt_s"]))
        first, second = series[:2]
        f = {k: float(x) for k, x in first.items() if k != "hull"}
        check(abs(f["release_m_s"]-release) < .001 and f["count"] == count[hull], label+" launch contract matches the shot")
        diff = max(abs(float(second[k])/f[k]-1) for k in ("sum_gain_J_kg", "sum_brake_J_kg", "sum_dv_m_s"))
        check(diff < .015, label+" work and impulse change less than 1.5% on halving the sample interval")
        launch = .5*count[hull]*mass[hull]*release**2
        launch_j = count[hull]*mass[hull]*release
        # Initial release measured in the parent frame. Matched opposite launch
        # impulses cancel for Gannets. Each red parent has one outboard cluster.
        parent_kick = 0 if hull == "needle" else launch_j/count[home]/mass[home]
        kick_energy = .5*count[home]*mass[home]*parent_kick**2
        step = (f["last_s"]-f["first_s"])/(count[hull]-1)
        absolute = f["sum_dv_m_s"]*mass[hull]
        gain = f["sum_gain_J_kg"]*mass[hull]
        brake = f["sum_brake_J_kg"]*mass[hull]
        correction = bound(f["first_s"], 190)*(1.03*absolute+launch_j)
        correction += recoil(1.03*absolute+launch_j)
        # Additional 5 m/s on every blue release covers inherited turret motion
        # relative to its aligned parent. For the red rotating sockets allow 30 m/s.
        spare = (5. if hull == "needle" else 30.)*launch_j
        # A 200 km patch bounds tidal acceleration during every fitted exit.
        gravity = mass[hull]*count[hull]*tidal*200e3*40*(f["max_m_s"]+200)
        gross = launch+kick_energy+spare+1.03*gain+correction+gravity
        back = .97*brake
        ledger[hull] = (gross, back)
        rate = launch/(step*count[hull])
        for name, key, value, units in [
            ("release", "release", launch/TJ, "TJ"),
            ("release per parent", "per_parent", launch/count[home]/TJ, "TJ"),
            ("release mean power", "rate", rate/TW, "TW"),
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
            ("fleet terminal heat", "fleetheat", loss*(gross/(1-loss)+back)/TJ, "TJ")
        ]:
            record("J11", label+" "+name, hull+"_"+key, value, units)
        trial("J11", label+" pays the entire chase in one room 08",
              metrics[hull+"_one"], "GJ", metrics[hull+"_cell"], "No reuse of braking charge at this test")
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


def carrier(flights, rotors):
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
    pod_bound = pods*(.5*235**2+235*(190+bound(267, 273)))
    check(payload_bound+pod_bound < allowance, "Allowance covers three payload spin-ups and all sixteen launcher kicks")
    gross = (e["plus"]+e["turn_plus"]+e["upper"]+e["tide"]+e["recoil"]+salvo+slew+allowance)
    back = e["minus"]+e["turn_minus"]+returned+slew-peak_head
    spending, heat = deposit(gross, back, loss)
    cover = (shield_end-shield_start)*field_heat
    cold = metrics["cool"]*GW
    damaged = metrics["damaged"]*GW
    # No credit for unused steady-state rejection before heat arrives.
    full_heat = heat+cover+307*max(0, idle+external_heat-cold)
    one_lost = heat+cover+307*max(0, idle+external_heat-damaged)
    thrust = norm(mul(dry, sub(v3, v0)))
    pulse_peak = e["peak"]+metrics["head_peak"]*TW/(1-loss)
    analytic = unsampled_bound(metrics["head_peak"]*TW)
    fwd, up, *_ = attitude(307)
    tag = combination((4114, fwd), (121, up), (510, cross(fwd, up)), (1, sub(p3, MOUTH)))
    depth = -dot(tag, COLD)
    offset = norm(cross(tag, COLD))
    force = e["max_force"]
    rated_heat = 9*TW
    launch_peak = (metrics["needle_peak"]+2.1*metrics["needle_rate"])*TW
    # Test a recovery failure without quietly converting energy into nothing.
    lo, hi = 0., .1
    for _ in range(60):
        mid = (lo+hi)/2
        if deposit(gross, back, mid)[1]+cover < bank["sound"]:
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
        ("Input envelope before losses", "gross", gross/PJ, "PJ"),
        ("Braking before losses", "regen", back/PJ, "PJ"),
        ("Debit after both directions", "debit", spending/PJ, "PJ"),
        ("Unspent charge lower bound", "residual", (store-spending)/PJ, "PJ"),
        ("Peak electrical including projector slew", "peak", pulse_peak/PW, "PW"),
        ("Analytic upper power bound over the burn", "analytic", analytic/PW, "PW"),
        ("Peak clock", "peak_time", e["peak_t"], "s"),
        ("Converter and return heat", "waste", heat/TJ, "TJ"),
        ("Six-root transient heat", "cover", cover/TJ, "TJ"),
        ("Combined pulse and service heat", "combined", full_heat/TJ, "TJ"),
        ("One spar isolated from T+0", "hurt", one_lost/TJ, "TJ"),
        ("Thermal margin when intact", "margin", (bank["sound"]-full_heat)/TJ, "TJ"),
        ("Largest loss fraction supported", "threshold", lo, "fraction"),
        ("Minimum return path operating", "recovery", 1-(bank["sound"]-full_heat)/back/(1-loss), "fraction"),
        ("Peak converter heating", "peak_heat", pulse_peak*loss/TW, "TW"),
        ("Peak specific heating across active thermal bank", "Kdot", pulse_peak*loss/(bays["sound", 9]*active*cp), "K/s"),
        ("Throughput demanded of storage mass", "spec_peak", pulse_peak/bays["sound", 8]/1e6, "MW/kg"),
        ("Quarter second transient heat bridge", "bridge", .25*pulse_peak*loss/TJ, "TJ"),
        ("Minimum coverage of active buffer", "available", full_heat/bank["sound"], "fraction"),
        ("One spar recovery time remaining", "after_spar", (bank["sound"]-one_lost)/(idle+external_heat-damaged), "s")
    ]:
        record("J11", name, key, value, units)
    for label, x, units, cap, why in [
        ("Single pulse store", gross/((1-loss)*PJ), "PJ", store/PJ, "No braking credit needed for capacity"),
        ("Continuous supply for turn", metrics["delta"]*1000, "TJ", metrics["only_plant"], "Ignore peak shape for this test"),
        ("A second full reactor for turn", metrics["delta"]*1000, "TJ", metrics["double_energy"], "Both run flat out"),
        ("Continuous services and all six roots", (baseline+field_power)/TW, "TW", rated/TW, "Independent of the impulse path"),
        ("Peak bus with all bearing drives", pulse_peak/PW, "PW", CARRIER_PEAK/PW, "25 ms turn step"),
        ("Peak thermal handling", pulse_peak*loss/TW, "TW", rated_heat/TW, "Distributed heat delivery is an assumption"),
        ("Continuous analytic rate envelope", analytic/PW, "PW", CARRIER_PEAK/PW, "No dependence on sampled peak"),
        ("Continuous analytic thermal envelope", analytic*loss/TW, "TW", rated_heat/TW, "No dependence on sampled peak"),
        ("Put the tab 200 m further outboard", offset+200, "m", 780., "Ordinary alignment still matters"),
        ("One cold bank inaccessible", full_heat/TJ, "TJ", .75*bank["sound"]/TJ, "75 percent of otherwise active mass"),
        ("One spar isolated for 307 s", one_lost/TJ, "TJ", bank["sound"]/TJ, "No material detached"),
        ("Sail completely dark until latch", (heat+cover+307*(idle+external_heat))/TJ, "TJ", bank["sound"]/TJ, "Start with a cold bank"),
        ("One spare ship for power", full_heat/TJ, "TJ", bank["sound"]/TJ, "Extra energy does not cool the first ship"),
        ("Carrier and Edda badly matched", (spending+250*e["j"]/(1-loss))/PJ, "PJ", store/PJ, "250 m/s adverse extra mismatch along the impulse path"),
        ("Initial Gannet release plus chase", launch_peak/TW, "TW", 100., "Binned positive work and twice the release mean, excluding the frame margin"),
        ("Carrier retains one fighter at the dry check", mass["needle"]/1000, "t", dry*1e-9, "Prior to capture a mass error of 60 t is too large"),
    ]:
        trial("J11", label, x, units, cap, why)
    sweep = [["one_way_loss_pct", "energy_PJ", "charge_left_PJ", "converter_TJ", "total_TJ", "one_spar_TJ", "fits_intact", "fits_one_spar"]]
    for i in range(101):
        f = i/10000
        cost, q = deposit(gross, back, f)
        normal, partial = full_heat+q-heat, one_lost+q-heat
        sweep.append([i/100, cost/PJ, (store-cost)/PJ, q/TJ, normal/TJ, partial/TJ,
                      int(normal < bank["sound"]), int(partial < bank["sound"])])
        if i in [30, 35, 40, 45, 50, 100]:
            trial("J11", f"{i/100:.2f}% one-way loss", normal/TJ, "TJ", bank["sound"]/TJ, "All brake paths operating")
    for r in [1., .98, .95, 0.]:
        q = deposit(gross, back, loss, r)[1]+cover
        trial("J11", f"{100*r:g}% of braking work reaches converter", q/TJ, "TJ", bank["sound"]/TJ, "Balance becomes heat on board")
    output("loss", sweep)
    check(0 < spending < store < charge_time*charge_power*charge_eta, "The three-day electrical dock feed fills the pulse store")
    check(gross/(1-loss) < store and pulse_peak < analytic < CARRIER_PEAK, "The turn fits both the 24 PJ store and 3 PW bus")
    check(full_heat < one_lost < bank["sound"] and analytic*loss < rated_heat,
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
    min_lateral = min(hypot(ARKS[i][1]-ARKS[j][1], ARKS[i][2]-ARKS[j][2]) for i in range(3) for j in range(i))
    tails = []
    gaps = []
    rows = [["berth", "axis_distance_m", "domain_radius_m", "clearance_m", "nose_at_near_face_s",
             "centre_at_plane_s", "tail_at_plane_s", "tail_speed_m_s", "tail_clear_of_far_face_s",
             "energy_through_plane_PJ", "coordinate_peak_m_s2"]]
    for j in range(3):
        a = when(j, GATE[0]-half_gate-length_ark)
        b = when(j, GATE[0])
        tail = when(j, GATE[0]+length_ark)
        u = ark(tail, j)[1]
        far = when(j, GATE[0]+length_ark+half_gate)
        gaps.append(inner-radial[j]-domain)
        gain = .5*mass["ark"]*(u*u-208**2)
        tails.append(gain)
        rows.append([j+1, radial[j], domain, gaps[-1], a, b, tail, u, far, gain/PJ, ark(322, j)[2]])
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
    delivered = 1.90*TW*charge_eta*charge_time
    arrival = .5*dry*(v*v-1597**2)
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
        ("Deliver same electrical pulse through a 60 PW terminal", gate_peak/PW, "PW", 60., "Increasing total stored energy alone fails"),
        ("Arrival braking into empty storage", arrival*(1-loss)/PJ, "PJ", 400., "Matched local endpoint references assumed"),
        ("Additional 10 km/s uncompensated velocity from rest", .5*dry*1e8/PJ, "PJ", GATE_STORE/PJ, "Even before the passenger pulse"),
    ]:
        trial("J11", name, x, label, upper, why)
    check(0 < radius_ark < domain < inner-max(radial) and min_lateral > 2*domain, "Three rotating pressure envelopes fit without overlap")
    check(differential < pressure and 2*center_gradient+wall > pressure, "A doubled gradient fails the stipulated cell limit")
    check(total < GATE_STORE < delivered and gate_peak < GATE_PEAK and hot < bank["gate"], "Station pulse clears capacity, thermal bank and rate limits")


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
    output("results", [results[0]]+sorted(results[1:], key=lambda x: x[0]))
    output("alternatives", [tests[0]]+sorted(tests[1:], key=lambda x: x[0]))
    files["checks.txt"] = "".join("PASS  "+s+"\n" for s in verification)
    # A single HTML file. No external data fetches when opened from a download.
    chart = [[float(r["second"]), round(float(r["pulse_PW"]), 7)]
             for r in csv.DictReader(io.StringIO(files["turn.csv"])) if float(r["second"]) >= 260]
    keys = ("sound_bank threshold cover gross regen cool damaged idle_area fitted_low peak analytic "
            "sweep strip growth pair foundry impact taper gate_face station bystander held_distance "
            "sep angle dark umbra shadow_time ring speed bound extreme opening ark_peak gate_cost "
            "gravity real_peak wet_g gate_sink gate_heat").split()
    packed = {
        "m": {k: round(metrics[k], 10) for k in keys},
        "chart": chart, "yaw50": dimensions["aft_narrow"],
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
          (metrics["debit"], metrics["combined"], metrics["sound_bank"], metrics["peak"]))
    print("Terminal %.3f PJ of 440, heat %.3f PJ of %.3f, peak %.3f PW" %
          (metrics["gate_cost"], metrics["gate_heat"], metrics["gate_sink"], metrics["ark_peak"]))


if __name__ == "__main__":
    main()

