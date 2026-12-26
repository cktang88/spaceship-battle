#!/usr/bin/env python3
"""Audit the drive schedule from measured mesh and actor tables.

Run from the project root after source environment.sh. Default is read only.
"""
from __future__ import annotations

import argparse
import csv
import shutil
from math import ceil, expm1, isclose, pi, sqrt
from pathlib import Path

import numpy as np
from scipy.optimize import brentq

import constraints as c
from dynamics import (A0, A1, ETA, FLUX, KNOTS, PAD_AREA, PADS, Q, RESERVE, USABLE, Allocation,
                      Layout, Motion, continuous_limits, dot, norm, step)
from local import cone, matrix, unconstrained, validate


DEST = Path(__file__).resolve().parent
ledger = [["quantity", "value", "unit"]]
sheets = {"sizing": ledger}
checks = []
# The heads use a separate converter. Use the J07 simultaneous upper limit.
J11 = {r["key"]: float(r["value"]) for r in c.probe("results")}
HEADS = .35*c.bearing_motion()[2]


def report(key, value, unit):
    ledger.append([key, value, unit])
    return value


def check(condition, description):
    if not condition:
        raise ArithmeticError(description)
    checks.append("PASS  "+description)


def read(folder, name):
    with (folder/(name+".csv")).open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def rectangle(row):
    return row.get("shape", "ellipse")=="rectangle"


def footprint(row):
    return (4. if rectangle(row) else pi)*float(row["r_y_m"])*float(row["r_z_m"])


def slots(rows, required=False):
    apertures = [b for b in rows if rectangle(b)]
    if required or apertures:
        check(len(apertures)==6 and all(b["hull"]=="needle" and
              abs(float(b["x_m"])+16.66)<.001 and abs(float(b["y_m"])+.36)<.001 and
              abs(abs(float(b["z_m"]))-3.625)<.001 and abs(float(b["r_y_m"])-.87)<.001 and
              abs(float(b["r_z_m"])-3.125)<.001 and abs(float(b["aft_probe_x_m"])+16.67)<.001
              for b in apertures), "Gannet has two measured 6.25 by 1.74 metre rectangular drives at every level")
        check(all(float(b["blocked_sum_m2"])<.0001 for b in apertures),
              "Every Gannet slot clears the aft prism within 0.0001 square metre of projected area")
        for detail in range(3):
            pair = [float(b["z_m"]) for b in apertures if int(b["detail"])==detail]
            if len(pair)!=2 or pair[0]*pair[1]>=0.:
                raise ArithmeticError("Slots must be on opposite sides of the Gannet")


def fleet(rows, bracketing, ship):
    data = [["hull", "name", "length_m", "height_m", "beam_m", "tonnes", "length_in_Gannets",
             "mass_in_Gannets", "mouths", "min_diameter_eq_m", "max_diameter_eq_m",
             "area_m2", "light_envelope_m2", "per_kt_m2", "frac_box_face",
             "test_axial_m_s2", "room01_t_per_m2", "area_lod1_vs_lod2", "area_lod0_vs_lod2"]]
    for h, info in c.ships.items():
        groups = [[b for b in rows if b["hull"]==h and int(b["detail"])==k] for k in range(3)]
        length, height, beam = (float(info[k]) for k in ("length", "height", "beam"))
        area = [sum(footprint(r) for r in g) for g in groups]
        A = area[2]
        diam = [2.*float(b["r_eq_m"]) for b in groups[2] if not rectangle(b)]
        light = None if len(diam)<len(groups[2]) else A*.738**2
        mass = c.mass[h]
        data.append([h, info["name"], length, height, beam, mass/1e3, length/38., mass/c.mass["needle"],
                     len(groups[2]), min(diam, default=None), max(diam, default=None), A, light,
                     A*1.e6/mass, A/(height*beam), A*USABLE*Q/mass if A else None,
                     c.bays[h, 1]/1.e3/A if A else None, area[1]/A if A else None, area[0]/A if A else None])
        if len(set(map(len, groups)))!=1:
            raise ArithmeticError("Different ring count across detail levels on "+h)
    sheets["fleet"] = data
    count = 2 if any(map(rectangle, rows)) else 3
    check([x[8] for x in data[1:]]==[11, 3, 3, count, 4, 9, 18, 18, 18, 2, 0],
          f"All {86+count} mouths across the registered hulls agree in count at three detail levels")
    check(all(abs(float(b["r_y_m"])*float(b["r_z_m"])/float(b["r_eq_m"])**2-1.)<1.e-8 for b in rows if not rectangle(b)),
          "Every equal-area radius reproduces the fitted ellipse")
    sites = [b for b in bracketing if b["site"]=="inboard"]
    check(len(sites)==8 and all(b["columns"]==b["bracketed"] for b in sites)
          and all(tuple(p) in [tuple(float(b[k+"_m"]) for k in "xyz") for b in sites] for p in PADS),
          "Four proposed pad centres have full measured coverage above and below at 1 and 2 metre spacing")
    check(any(b["columns"]!=b["bracketed"] for b in bracketing if b["site"]=="outboard"),
          "The earlier outboard placement leaves the measured envelope")
    check(np.array_equal(np.flatnonzero(ship.primary)+1, np.arange(7, 12)),
          "Exactly the centre and four outer rings are scheduled as primaries")
    report("primary_area", ship.A[ship.primary].sum(), "m2")
    report("reserve_area", ship.A[~ship.primary].sum(), "m2")
    report("four_pad_mass_at_one_tonne_per_m2", 4*PAD_AREA, "t")
    report("five_pad_mass_at_one_tonne_per_m2", 5*PAD_AREA, "t")
    report("room03_remaining", c.bays["sound", 3]/1e3-5*PAD_AREA, "t")
    report("room03_areal_ceiling", c.bays["sound", 3]/1e3/(5*PAD_AREA), "t/m2")


def motion_check(ship):
    times = np.array([float(b["second"]) for b in c.probe("positions") if float(b["second"])<=307.])
    sample = Motion(times)
    for i, t in enumerate(times):
        p, v = c.coast(t)
        f, up, _, H, _ = c.attitude(t)
        B = sample.B[i]
        if (norm(sample.p[i]-p)>1.e-7 or norm(B.T@sample.v[i]-v)>1.e-8
                or norm(B[0]-f)+norm(B[1]-up)>1.e-10 or norm(B.T@(c.I*sample.w[i])-H)>50.
                or abs(sample.relative[i]-c.norm(c.match(t, p)))>1.e-7):
            raise ArithmeticError("Mismatch with J11 at "+str(t))
    check(len(times)>200, "Position, velocity, attitude, angular momentum and reference match J11 through latch")
    # Derivative of port-frame angular momentum, independent of body Euler equations.
    interior = np.array([t+.025 for t in np.arange(0., 307., .1)])
    m = Motion(interior)
    h = .0001
    diff = np.array([c.sub(c.attitude(t+h)[3], c.attitude(t-h)[3]) for t in interior])/(2.*h)
    calc = np.einsum('nji,nj->ni', m.B, m.T)
    check(norm(calc-diff).max()<1.e-7*norm(m.T).max(), "Euler torque matches the port-frame angular momentum derivative")
    at = lambda t: Motion([t])
    zero = brentq(lambda t: at(t).F[0, 0], 279., 283.)
    work = brentq(lambda t: dot(at(t).F, at(t).v)[0], 279., 292.)
    report("first_forward_component", zero, "s")
    report("first_positive_translation_work", work, "s")
    report("force_peak", c.dry*max(norm(A0), norm(A1))/1e12, "TN")
    report("required_gross_primary_at_latch", at(307.).F[0, 0]/(USABLE*Q), "m2")
    report("initial_light_weighted_full_resultant", norm(at(279.).F[0])/(.058*ship.A.sum()*USABLE)/1e6,
           "MN/m2")
    pressure = at(307.).F[0, 0]/(USABLE*ship.A[ship.primary].sum())
    report("primary_loading_if_light_only", pressure/.738**2/1e6, "MN/m2")
    report("minimum_primary_fraction", USABLE*pressure/Q, "fraction")
    report("minimum_primary_diameter_scale", sqrt(pressure/Q), "ratio")
    report("minimum_primary_diameter_scale_at_half_rating", sqrt(2.*pressure/Q), "ratio")
    # Fixed centres in the fitted YZ plane. A common size increase first
    # closes the gap between a vertically aligned outboard pair.
    report("outer_pair_touch_scale", abs(ship.r[7, 1]-ship.r[8, 1])/(2.*ship.outer_y), "ratio")
    report("effective_half_frame_section_at_500MPa", .5*c.dry*norm(A1)/5.e8, "m2")
    report("boxcar_100ms_position_error_bound", norm(A1)*.05**2/6., "m")
    report("boxcar_100ms_speed_error_bound", norm(A1)*.05/2., "m/s")


def conventional():
    # Unit conversions are exact definitions. Acceleration path costs include
    # braking. The same final dry mass is carried through the terminal turn.
    replay = c.integrate(.025)
    dv = replay["j"]/c.dry
    F = c.dry*norm(A1)
    report("integral_acceleration", dv, "m/s")
    report("endpoint_velocity_difference", c.norm(c.sub(c.v3, c.v0)), "m/s")
    report("photons_for_path", replay["j"]*c.c, "J")
    lbf, inch = .45359237*c.g, .0254
    rs = ceil(F/(512300.*lbf))
    report("RS25_equivalents", rs, "engines")
    report("RS25_dry_mass", rs*7775.*.45359237/1.e9, "Mt")
    report("RS25_ideal_envelope_sum", rs*pi*(96.*inch/2.)**2/1e6, "km2")
    report("SLS_core_lengths_per_keel", c.length/64.6, "ratio")
    report("SLS_empty_core_masses_per_dry_carrier", c.dry/85275., "ratio")
    ve = 452.*c.g
    prop = c.dry*expm1(dv/ve)
    report("RS25_effective_speed", ve, "m/s")
    report("RS25_propellant", prop/1e9, "Mt")
    report("RS25_ideal_jet_equivalent", .5*prop*ve**2/1e15, "PJ")
    report("RS25_peak_flow", F/ve/1e6, "kt/s")
    for thrust in (5.3, 5.4, 5.5):
        power_per_force = 99000./thrust
        report(f"Hall_at_{thrust}N_peak", power_per_force*F/1e15, "PW")
        report(f"Hall_at_{thrust}N_constant_mass_floor", power_per_force*replay["j"]/1e15, "PJ")
    for fraction in (1., .6):
        speed = 2.*fraction*99000./5.4
        mass = c.dry*expm1(dv/speed)
        report(f"Hall_{fraction:g}_beam_speed_ceiling", speed, "m/s")
        report(f"Hall_{fraction:g}_propellant_floor", mass/1e9, "Mt")
        report(f"Hall_{fraction:g}_variable_mass_electric_floor", mass*speed*(99000./5.4)/1e15, "PJ")
    check(prop>1.e9 and mass>1.e9, "Both expendable-mass examples exceed the 48 tonne trim at the same final mass")


def expose(ship, solve):
    marks = [267.+1.e-7, 279., 279.24, 280., 281., 282.082, 283.2, 285.84, 289., 294.,
             299.-1.e-7, 299.+1.e-7, 302.+1.e-7, 305.+1.e-7, 307.]
    m = Motion(marks)
    a = Allocation(ship, m)
    moments = [["second", "Fx_TN", "Fy_TN", "Fz_TN", "Tx_PNm", "Ty_PNm", "Tz_PNm",
                "resultant_angle_deg", "engaged_primary_m2", "stern_q_MN_m2", "peak_pad_GN",
                "forward_cone_low_deg", "forward_cone_high_deg", "reversible_q_low_MN_m2",
                "reversible_q_high_MN_m2", "reversible_sum_force_TN",
                "dual_f1", "dual_f2", "dual_f3", "dual_t1", "dual_t2", "dual_t3",
                "cone_f1", "cone_f2", "cone_f3", "cone_t1", "cone_t2", "cone_t3"]]
    forces = [["second", "site", "x_m", "y_m", "z_m", "available_m2", "Fx_GN", "Fy_GN", "Fz_GN",
               "q_MN_m2", "local_work_TW", "absolute_electrical_TW", "absolute_heat_GW",
               "stern_only_Fx_GN", "stern_only_Fy_GN", "stern_only_Fz_GN",
               "angle_only_Fx_GN", "angle_only_Fy_GN", "angle_only_Fz_GN"]]
    if not solve:
        stored = read(DEST, "moments")
        vectors = read(DEST, "forces")
    for i, t in enumerate(marks):
        target = np.r_[m.F[i]/1e12, m.T[i]/1e15]
        if solve:
            low, high, witness, dual = unconstrained(ship, target)
            ca, cb, aim, sep = cone(ship.r, target)
        else:
            row = stored[i]
            values = vectors[15*i:15*i+11]
            def forces_for(channel):
                return np.array([[float(r[f"{channel}_F{a}_GN"]) for a in "xyz"] for r in values])/1e3
            def work(channel):
                return np.array([float(row[channel+"_"+k]) for k in ("f1", "f2", "f3", "t1", "t2", "t3")])
            low, high = [float(row[f"reversible_q_{x}_MN_m2"]) for x in ("low", "high")]
            witness, dual = forces_for("stern_only"), work("dual")
            ca = cb = aim = sep = None
            if row["forward_cone_low_deg"]:
                ca, cb = [float(row[f"forward_cone_{x}_deg"]) for x in ("low", "high")]
                aim, sep = forces_for("angle_only"), work("cone")
        validate(ship, target, low, high, witness, dual, ca, cb, aim, sep)
        moments.append([t, *target, m.alignment[i] if norm(m.F[i]) else None,
                        a.engaged[i, :11].sum(), a.axial[i]/1e6, a.pad[i]/1e9, ca, cb,
                        low, high, norm(witness).sum(), *dual, *(sep if sep is not None else [None]*6)])
        for j, label in enumerate(a.labels):
            forces.append([t, label, *a.positions[j], a.engaged[i, j], *(a.forces[i, j]/1e9),
                           a.q[i, j]/1e6, a.power[i, j]/1e12, a.rated[i, j]/1e12,
                           a.loss[i, j]/1e9, *(witness[j]*1e3 if j<11 else [None]*3),
                           *(aim[j]*1e3 if j<11 and aim is not None else [None]*3)])
    sheets["moments"] = moments
    sheets["forces"] = forces
    check(all(r[14]-r[13]<.001 for r in moments[1:]), "Independent lower and upper local load witnesses agree within 0.001 MN per square metre")
    check(moments[-1][11]>86. and moments[-1][13]>10. and moments[2][1]<0.,
          "Stern steering alone fails at onset and exceeds the chosen load rating at latch")


def schedule(ship):
    steps = {}
    for dt in (.05, .025):
        # Keep probes just to either side of acceleration jumps out of integrals.
        mid = dt*(np.arange(round(307./dt))+.5)
        points = np.r_[mid, np.array(KNOTS[1:])-1e-7, np.array(KNOTS[:-1])+1e-7, 307.]
        m = Motion(points)
        a = Allocation(ship, m)
        # A common converter in J11 books positive kinetic work on translation
        # and on rotation separately. Here each point can be regenerating
        # while another is drawing power. Only add positive extra cycles.
        cycle = np.maximum(a.local-m.central, 0.)[:len(mid)].sum()*dt
        extra = np.maximum(a.reference.sum(axis=1)-m.upper, 0.)[:len(mid)].sum()*dt
        added, heat = c.deposit(cycle+extra, cycle, c.loss)
        rate = (a.local+a.reference.sum(axis=1)+HEADS+m.tide)/ETA
        waste = a.loss.sum(axis=1)+(HEADS+m.tide)*c.loss/ETA
        steps[dt] = np.array([cycle, extra, rate.max(), a.pad.max()])
        if dt==.05:
            del a, m
            continue
        check(a.ferr<.01 and a.terr<5. and a.error<10.,
              "The apportioned forces reproduce all components within 0.01 N and 5 N m, local powers within 10 W")
        check(max(abs(steps[.025]/steps[.05]-1.))<.001,
              "Halving the midpoint interval changes extra cycling, reference, peak draw and pad load by under 0.1 percent")
        report("peak_torque", norm(m.T).max(), "N m")
        report("peak_pad", a.pad.max()/1e9, "GN")
        report("peak_pad_time", points[a.pad.argmax()], "s")
        report("peak_pad_required_gross", a.pad.max()/(USABLE*Q), "m2")
        report("peak_ring_density", a.axial.max()/1e6, "MN/m2")
        report("peak_pad_density", a.q[:, 11:].max()/1e6, "MN/m2")
        report("peak_ring_flux", a.flux[:, :11].max()/1e9, "GW/m2")
        report("peak_pad_flux", a.flux[:, 11:].max()/1e9, "GW/m2")
        report("peak_pad_electric", a.rated[:, 11:].max()/1e12, "TW")
        report("peak_four_pads_electric", a.rated[:, 11:].sum(axis=1).max()/1e12, "TW")
        report("peak_pad_heat", a.loss[:, 11:].max()/1e9, "GW")
        total_pad = dt*a.loss[:len(mid), 11:].sum(axis=0)
        report("four_pad_heat", total_pad.sum()/1e12, "TJ")
        report("hottest_pad", total_pad.max()/1e12, "TJ")
        report("hottest_pad_local_thermal_mass", total_pad.max()/(c.cp*c.delta_T)/1e3, "t")
        report("pad_quarter_second_bridge", .25*a.loss[:, 11:].max()/(c.cp*c.delta_T)/1e3, "t")
        report("extra_each_way", cycle/1e15, "PJ")
        report("extra_unsigned_reference", extra/1e15, "PJ")
        report("extra_electric_debit", added/1e15, "PJ")
        report("extra_converter_heat", heat/1e12, "TJ")
        report("total_peak_electric", rate.max()/1e15, "PW")
        report("total_peak_thermal", waste.max()/1e12, "TW")
        bounds = continuous_limits(ship, m, a, dt, HEADS)
        for key, x in bounds.items():
            label, unit = key.split("_", 1) if key.startswith(("alpha_", "beta_", "w_")) else key.rsplit("_", 1)
            for end in ("_GN_s", "_MN_m2", "_GW_m2", "_Nm_s", "_per_m"):
                if key.endswith(end):
                    label, unit = key[:-len(end)], end[1:]
            report("bound_"+label, x, unit)
        check(bounds["throughput_PW"]<3. and bounds["peak_loss_TW"]<9. and bounds["intake_GW_m2"]<FLUX/1e9,
              "Continuous turn and simultaneous head power envelopes fit 3 PW, 9 TW and 5 GW per active square metre")
        check(max(bounds["pad_density_MN_m2"], bounds["ring_MN_m2"])<Q/1e6,
              "The between-sample bound fits the assigned loading on all nominal primary and steering sites")
        check(J11["combined"]+heat/1e12<c.bank["sound"]/1e12
              and J11["gross"]+(cycle+extra)/1e15<c.store/1e15*ETA,
              "J11 with the full extra cycles and unsigned branch allowance fits the active bank and unregenerated store")
        del a
    return m


def faults(ship, m):
    # Use every carrier grid point. All losses are electrical isolation in
    # place, independent of the separate mass certification.
    cases = [
        ("five primaries", {}),
        ("all eleven", dict(assist=True)),
        ("80 percent usable", dict(fill=.80)),
        ("load on light envelope", dict(throat=.738**2)),
        ("outer 8 out", dict(off=(8,))),
        ("outer 8 out plus reserves", dict(assist=True, off=(8,))),
        ("centre out plus reserves", dict(assist=True, off=(7,))),
        ("centre out plus reserves and axial spill", dict(assist=True, off=(7,), spill=True)),
        ("centre and outer 8 out plus reserves and spill", dict(assist=True, off=(7, 8), spill=True)),
        ("half box inertia", dict(factor=.5)),
        ("1.5 times box inertia", dict(factor=1.5)),
        ("double box inertia", dict(factor=2.)),
    ]
    cases += [(f"{name} pad out", dict(missing=j)) for j, name in enumerate(ship.labels[-4:])]
    for i, axis in enumerate("XYZ"):
        for dx in (-50., 50.):
            cases.append((f"centre of mass {axis} {dx:+g} m", dict(com=dx*np.eye(3)[i])))
    results = [["case", "peak_axial_MN_m2", "peak_pad_MN_m2", "peak_pad_GN",
                "peak_flux_GW_m2", "pad_time_s", "fits_sample_load_and_flux"]]
    for label, opts in cases:
        a = Allocation(ship, m, **opts)
        if a.ferr>.01 or a.terr>10.:
            raise ArithmeticError("Invalid fallback on "+label)
        fits = a.q.max()<=Q*(1.+1.e-12) and a.flux.max()<=FLUX
        results.append([label, a.axial.max()/1e6, a.q[:, 11:].max()/1e6, a.pad.max()/1e9,
                        a.flux.max()/1e9, m.t[a.pad.argmax()], "yes" if fits else "no"])
        del a
    sheets["faults"] = results
    ranking = {r[0]: r[-1] for r in results}
    check(ranking["five primaries"]=="yes" and ranking["80 percent usable"]=="no"
          and ranking["centre out plus reserves"]=="no"
          and ranking["centre out plus reserves and axial spill"]=="yes",
          "Isolating the centre distinguishes axial-only dispatch from a shared fallback")


def write_tables(save):
    for name, data in sheets.items():
        p = DEST/(name+".csv")
        lines = [["" if v is None else format(v, ".15g") if isinstance(v, float) else str(v)
                  for v in row] for row in data]
        if save:
            with p.open("w", encoding="utf-8", newline="") as f:
                csv.writer(f, lineterminator="\n").writerows(lines)
        else:
            saved = list(csv.reader(p.open(encoding="utf-8", newline="")))
            if len(saved)!=len(lines):
                raise ArithmeticError("Different row count on "+name)
            for i, (old, new) in enumerate(zip(saved, lines)):
                if len(old)!=len(new):
                    raise ArithmeticError("Different columns on "+name)
                for j, (a, b) in enumerate(zip(old, new)):
                    if a==b:
                        continue
                    try:
                        if isclose(float(a), float(b), rel_tol=3.e-6, abs_tol=1.e-6):
                            continue
                    except ValueError:
                        pass
                    raise ArithmeticError(f"{name} row {i+1} column {j+1} has {a}, expected {b}")
    output = "\n".join(checks)+"\n"
    p = DEST/"checks.txt"
    if save:
        p.write_text(output, encoding="utf-8")
    elif output!=p.read_text(encoding="utf-8"):
        raise ArithmeticError("Different verification list")
    print(f"{len(checks)} drive checks passed, {len(sheets)} tables", "written" if save else "verified")


def drones(mounts, trains, corners):
    data = [["hull", "mass_kg", "pass_witness_m_s2", "pass_MN", "required_m2", "all_m2",
             "pair_m2", "all_MN_m2", "pair_MN_m2", "light_only_MN_m2", "all_vector_rank",
             "peak_sampled_torque_MNm", "peak_sampled_mechanical_GW_m2", "all_spin_gain_TJ",
             "all_spin_return_TJ", "peak_pitch_deg", "peak_turn_rad_s"]]
    for hull in ("needle", "razor"):
        group = [b for b in mounts if b["hull"]==hull and int(b["detail"])==2]
        areas = [footprint(b) for b in group]
        points = np.array([[float(b[k+"_m"]) for k in "xyz"] for b in group])
        total = sum(areas)
        pair = sum(sorted(areas)[:2])
        tracks = sorted((d for d in trains if d["hull"]==hull), key=lambda d:float(d["dt_s"]))
        if [float(row["dt_s"]) for row in tracks]!=[.03125, .0625, .125]:
            raise ArithmeticError("Expected three time steps")
        fast, mid, _ = tracks
        val = lambda k: float(fast[k])
        mass = c.mass[hull]
        force = val("pass_limit_m_s2")*mass
        rank = np.linalg.matrix_rank(matrix(points))
        data.append([hull, mass, val("pass_limit_m_s2"), force/1e6, force/(Q*USABLE), total,
                     pair, force/(total*USABLE*1e6), force/(pair*USABLE*1e6),
                     None if any(map(rectangle, group)) else force/(total*.738**2*USABLE*1e6), rank, mass*val("torque_Nm_kg")/1e6,
                     mass*val("peak_transport_W_kg")/(total*USABLE*1e9),
                     mass*val("spin_gain_J_kg_sum")/1e12, mass*val("spin_brake_J_kg_sum")/1e12,
                     val("peak_pitch_deg"), val("turn_rad_s")])
        check(int(fast["count"])==c.count[hull] and max(float(t["join_error_max_m_s"]) for t in tracks)<.05,
              hull+" rail and cubic velocity estimates agree within 5 cm/s across the entire fleet")
        check(abs(val("turn_rad_s")/float(mid["turn_rad_s"])-1.)<.02 and val("peak_pitch_deg")<89.,
              hull+" peak turn rate changes under 2 percent on the finer grid and the forward axis avoids vertical")
        check(val("impulse_over_90_fraction")>.35 and val("pass_limit_m_s2")>val("max_m_s2"),
              hull+" spends over 35 percent of sampled impulse behind the nose and has an analytic peak above the grid")
        fine = [r for r in corners if r["hull"]==hull and float(r["h_s"])==.0078125]
        check(max(float(r["max_rad_s"]) for r in fine)<.01,
              hull+" angular rate mismatch stays below 0.01 rad/s at the shortest window")
        rows = [r for r in fine if not r["join"].startswith("lead_")]
        check(len(rows)==9 and all(int(r["samples"])>1000 for r in rows),
              hull+" nine angular joins sampled on both sides")
    sheets["drones"] = data


def reserve(ship, coarse, solve):
    # At onset the first stern cue is still in the future. Certify failure
    # of each three-pad set even when allowed independently reversible forces.
    from types import SimpleNamespace
    onset = Motion([279.])
    target = np.r_[onset.F[0]/1e12, onset.T[0]/1e15]
    proofs = [["missing", "lower_MN_m2", "upper_MN_m2"]+
              [f"d{k}" for k in range(6)]+[f"p{i}_{j}_TN" for i in range(3) for j in "xyz"]]
    if not solve:
        stored = read(DEST, "three")
    for j, label in enumerate(ship.labels[-4:]):
        group = SimpleNamespace(r=np.delete(PADS, j, axis=0), A=np.full(3, PAD_AREA))
        if solve:
            low, high, witness, dual = unconstrained(group, target)
        else:
            arr = np.array(list(stored[j].values())[1:], dtype=float)
            low, high, dual, witness = arr[0], arr[1], arr[2:8], arr[8:].reshape(3, 3)
        validate(group, target, low, high, witness, dual, None, None, None, None)
        proofs.append([label, low, high, *dual, *witness.ravel()])
    sheets["three"] = proofs
    check(min(r[1] for r in proofs[1:])>Q/1e6, "Any three shoulder stations alone overload at the 279 s start")
    data = [["isolated", "centred_spare_peak_GN", "max_pad_GN", "upper_pad_GN",
             "upper_flux_GW_m2", "spare_peak_GN", "spare_TW", "spare_heat_GW", "spare_heat_TJ",
             "four_pad_heat_TJ", "extra_debit_vs_J11_PJ", "extra_heat_vs_J11_TJ", "upper_PW",
             "upper_heat_TW", "peak_spare_t_s", "spare_Fx_GN", "spare_Fy_GN", "spare_Fz_GN"]]
    # The spare has less load margin. Tighten the interpolation bound on the
    # terminal turn to a 5 ms grid. All earlier samples stay at 25 ms.
    finer = Motion(np.r_[np.arange(5600)*.005+279.0025, 279., 307.])
    for j, label in enumerate(ship.labels[-4:]):
        centre = Allocation(ship, coarse, missing=j, extra=np.zeros(3)).pad.max()
        m = coarse
        a = Allocation(ship, m, missing=j, extra=RESERVE)
        detail = Allocation(ship, finer, missing=j, extra=RESERVE)
        base = continuous_limits(ship, m, a, .025, HEADS)
        slope = base["pad_dF_GN_s"]
        pre = a.pad[m.t<279.].max()/1e9+.0125*slope
        pad = max(pre, detail.pad.max()/1e9+.0025*slope)
        # Re-evaluate the rate envelope with the sharper pad bound.
        limits = continuous_limits(ship, m, a, .025, HEADS, pad_limit=pad*1e9)
        dt, n = .025, 12280
        cycles = np.maximum(a.local-m.central, 0.)[:n].sum()*dt
        reference = np.maximum(a.reference.sum(axis=1)-m.upper, 0.)[:n].sum()*dt
        debit, heat = c.deposit(cycles+reference, cycles, c.loss)
        peak = a.magnitudes[:, -1].argmax()
        data.append([label, centre/1e9, max(a.pad.max(), detail.pad.max())/1e9, pad,
                     limits["intake_GW_m2"], a.magnitudes[peak, -1]/1e9, a.rated[:, -1].max()/1e12,
                     a.loss[:, -1].max()/1e9, dt*a.loss[:n, -1].sum()/1e12,
                     dt*a.loss[:n, 11:].sum()/1e12, debit/1e15, heat/1e12, limits["throughput_PW"],
                     limits["peak_loss_TW"], m.t[peak], *(a.forces[peak, -1]/1e9)])
        if (a.ferr>.01 or a.terr>10. or a.error>10. or limits["peak_loss_TW"]>=9.
                or limits["throughput_PW"]>=3. or limits["intake_GW_m2"]>=FLUX/1e9
                or J11["combined"]+heat/1e12>=c.bank["sound"]/1e12
                or J11["gross"]+(cycles+reference)/1e15>=c.store/1e15*ETA):
            raise ArithmeticError("Failed reserve limits on "+label)
        del a, detail
    sheets["reserve"] = data
    check(max(r[3] for r in data[1:])<Q*USABLE*PAD_AREA/1e9<max(r[1] for r in data[1:]),
          "The 830 m aft reserve carries each single pad outage while a central spare overloads under the same dispatch")


def verify_frames(bracketing):
    rows = read(DEST, "frames")
    points = np.array([[float(r[k+"_m"]) for k in "xyz"] for r in rows])
    check(len(rows)==5 and norm(points-np.vstack([PADS, RESERVE])).max()<.001
          and all(abs(float(r["active_m2"])-USABLE*PAD_AREA)<1. for r in rows),
          "All five built cassette frames match the assigned centres and active areas")
    check(min(float(r["lower_gap_m"]) for r in rows)>21. and
          abs(float(rows[-1]["upper_gap_m"])-float(rows[-1]["lower_gap_m"]))<.01,
          "The reserve frame clears the nearest guide by over 21 m with matching upper and lower bounds")
    spare = [b for b in bracketing if b["site"]=="reserve"]
    check(len(spare)==2 and all(b["columns"]==b["bracketed"] and float(b["min_bracket_m"])>370. for b in spare),
          "The reserve lies inside every sampled pre-installation column at both grid intervals")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--write", action="store_true", help="solve and replace the derived exhibits")
    group.add_argument("--check", action="store_true", help="verify the measured schedule and saved witnesses")
    group.add_argument("--reuse", action="store_true", help="regenerate with stored, independently checked local force witnesses")
    group.add_argument("--refresh", type=Path, help="validate new slot mounts and reuse carrier certificates")
    args = parser.parse_args()
    mounts = read(args.refresh or DEST, "mounts")
    slots(mounts, args.refresh is not None)
    ship = Layout(mounts)
    fleet(mounts, read(DEST, "shoulders"), ship)
    verify_frames(read(DEST, "shoulders"))
    drones(mounts, read(DEST, "lanes"), read(DEST, "joins"))
    motion_check(ship)
    conventional()
    m = schedule(ship)
    faults(ship, m)
    reserve(ship, m, args.write)
    expose(ship, args.write)
    write_tables(args.write or args.reuse or args.refresh is not None)
    if args.refresh is not None:
        shutil.copyfile(args.refresh/"mounts.csv", DEST/"mounts.csv")


if __name__=="__main__":
    main()
