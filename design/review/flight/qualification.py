"""Compare the frozen M30 ledger with a fresh survey. See replay.sh.

The shaft and small-vehicle tests are additional challenges to that ledger.
All mechanical calculations use SI. The binary meshes store kilometres.
"""
import csv
from itertools import combinations
from math import ceil, cos, pi, sin, sqrt
from pathlib import Path
import sys

import numpy as np

from mesh import MESH, ROOT, parts
import rotors
import constraints as c

ARCHIVE = ROOT / 'engineering'
sys.path.insert(0, str(ARCHIVE / 'drive'))
from dynamics import (FLUX, KNOTS, PAD_AREA, PADS, Q, RESERVE, USABLE, Allocation,
                      Layout, Motion, continuous_limits, pad_map)


def table(path):
    with path.open(newline='') as f:
        return list(csv.DictReader(f))


def figures(folder):
    return {r['key']: (float(r['value']), r['unit']) for r in table(folder / 'results.csv')}


def measure(name, key, unit, flight, reference=None):
    def fmt(x):
        return '' if x is None else format(x, '.9g')
    writer.writerow((name, key, unit, fmt(reference), fmt(flight)))


def directors(geometry, data):
    fixed, *moving = geometry
    assert len(moving) == 6 and fixed[0] == 0
    _, _, points, faces, _ = fixed
    radii, pivots, envelopes, scales = [], [], [], []
    for drive, joint, vertices, _, _ in moving:
        axis, pivot, rate = joint[:3].astype(float), joint[3:6].astype(float), joint[6]
        assert drive == 3 and abs(rate-.35) < 1.e-7
        axis /= np.linalg.norm(axis)
        p = (vertices.astype(float) - pivot) * 1000.
        axial = p @ axis
        transverse = p - np.outer(axial, axis)
        radius = np.linalg.norm(transverse, axis=1).max()
        radii.append(radius)
        pivots.append(pivot*1000.)
        envelopes.append(np.linalg.norm(p, axis=1).max())
        scales.append(1.72 if pivot[0] < 0 else 1.32 if pivot[0] < 1 else 1.20)
        if pivot[0] >= 0:
            continue
        # Rotate the actual vertices analytically. The tiny off-axis part
        # contributes a constant of at most 0.02 mm on either director.
        dz = abs(transverse[:, 2])
        ds = abs(np.cross(axis, transverse)[:, 2])
        offset = abs(pivot[2]*1000.+axis[2]*axial)
        for angle, key in ((.85, 'sweep'), (.50, 'narrow')):
            a = np.minimum(angle, np.arctan2(ds, dz))
            reach = (offset + dz*np.cos(a) + ds*np.sin(a)).max()
            assert abs(reach-data[key]) < .001

    assert sorted(scales) == [1.20, 1.20, 1.32, 1.32, 1.72, 1.72]
    assert abs(max(radii)-data['arm']) < .001
    other = min(np.linalg.norm(pivots[i]-pivots[j])-envelopes[i]-envelopes[j]
                for i, j in combinations(range(6), 2))
    assert other > 0
    measure('Sounding', 'minimum moving sphere gap', 'm', other)
    # A cylinder about each bearing encloses the moving faces through any
    # azimuth. At most 0.1 mm of radial or height error from axle skew.
    # Test each triangle box of the fixed hull, including both races.
    aft = [i for i, size in enumerate(scales) if size == 1.72]
    axis0 = pivots[aft[0]][[0, 2]]
    floors, rims, secondary = {}, [], []
    scale = np.fromfile(MESH/'sound2.dat', '<f4', count=3).astype(float)*1000.
    for i in aft:
        _, joint, vertices, _, _ = moving[i]
        assert np.linalg.norm(joint[[0, 2]]) < 1.e-7 and envelopes[i] < 500
        assert np.linalg.norm(pivots[i][[0, 2]]-axis0) < .0001
        side = int(np.sign(joint[1]))
        floors[side] = (side*vertices[:, 1].astype(float)*1000.).min()
        # The 8.1-unit core in J07 lies under a 160-sided dust cover.
        # Locate its first ring in the actual deck, using director.inl.
        level = pivots[i][1]-side*1.1*scales[i]*scale[1]
        row = abs(points[:, 1].astype(float)*1000.-level)<.001
        v = points[row][:, [0, 2]].astype(float)*1000.-axis0
        r = np.linalg.norm(v/scale[[0, 2]], axis=1)
        rim = v[abs(r-10.62*scales[i])<.0001]
        assert len(rim)==160
        rims.append(np.ptp(rim,axis=0))
    assert np.max(abs(rims[0]-rims[1])) < .001
    for axis, size in zip('XZ', rims[0]):
        measure('Sounding', 'fixed aft dust cover along '+axis, 'm', size)
    for i, (_,joint,v,_,_) in enumerate(moving):
        if i in aft:
            continue
        a = int(np.argmax(abs(joint[:3])))
        b, d = [k for k in range(3) if k!=a]
        assert np.linalg.norm(joint[[b, d]])<1.e-7 and envelopes[i]<500
        secondary.append((i,a,b,d,float(v[:,a].min())*1000.-.001,float(v[:,a].max())*1000.+.001))
    gap, possible = np.inf, 0.
    for begin in range(0, len(faces), 65536):
        p = points[faces[begin:begin+65536]].astype(float)*1000.
        lo, hi = p.min(axis=1), p.max(axis=1)
        d = np.maximum(0., np.maximum(lo[:, [0, 2]]-axis0, axis0-hi[:, [0, 2]]))
        radial = np.linalg.norm(d, axis=1) - max(radii)
        for vertical in (floors[1]-hi[:, 1], floors[-1]+lo[:, 1]):
            gap = min(gap, np.maximum(vertical, radial).min())
        # Other bearing races can share material with their drives.
        # Bound the radius of every unresolved fixed triangle.
        for i,a,b,d,h0,h1 in secondary:
            x, z = pivots[i][[b, d]]
            y = (lo[:, a]<=h1) & (hi[:, a]>=h0)
            if not y.any():
                continue
            dx = np.maximum(0., np.maximum(lo[y,b]-x, x-hi[y,b]))
            dz = np.maximum(0., np.maximum(lo[y,d]-z, z-hi[y,d]))
            hit = np.hypot(dx,dz)<=radii[i]+.001
            if hit.any():
                v = p[y][hit]
                possible = max(possible, np.hypot(v[:,:,b]-x,v[:,:,d]-z).max()+.001)
    gap -= .001
    assert gap > .62 and possible < 100.
    measure('Sounding', 'aft director to fixed hull lower gap', 'm', gap)
    measure('Sounding', 'outer limit of unresolved hub overlaps elsewhere', 'm', possible)

    # Each head's mass follows the room 22 split. Use its actual swept
    # radius for an upper moment of inertia. Reproduce the nonuniform
    # animation clock in Stage::captain and each phase in Trace::add.
    shares = np.array(scales)**3
    masses = c.bays['sound', 22]*.60*shares/(shares.sum()+2*.85**3)
    K = .5*masses*(.85*.35*np.array(radii))**2 / c.TJ
    u = np.linspace(0., 1., 801)[:, None]
    t = 255.+8.*u
    w = 1.-2.37*6.*u*(1.-u)/8.
    dw = -2.37*(6.-12.*u)/64.
    phase = .35*(t-2.37*u**2*(3.-2.*u))+.0006*np.array(pivots)[:, 0]
    p = K*(2*w*dw*np.cos(phase)**2-.35*w**3*np.sin(2*phase))
    # Bound |dP/dt| on the eight-second interval. The two end samples
    # use the one-sided derivatives inside the interval.
    a, j = 2.37*6/64, 2.37*12/512
    slope = (2*(a*a+j)+5*.35*a+2*.35**2)*K.sum()
    peak = abs(p).sum(axis=1).max()+.005*slope
    cycles = ceil(255*.35/pi)+ceil((307-263)*.35/pi)
    work = cycles*K.sum()+8*peak
    assert max(peak, .35*K.sum()) < data['head_peak'] and work < 35*data['head_kinetic']
    measure('Sounding', 'absolute bearing power upper bound', 'TW', max(peak, .35*K.sum()))
    measure('Sounding', 'bearing work upper bound each way', 'TJ', work)


def refine_pads(folder, cases, tiles):
    # Bound the very same controller more tightly than its uniform 5 ms
    # survey. Each jump lies on a 25 ms grid edge. Also check the values
    # at the jumps explicitly. Within an interval each force norm, then
    # their maximum, is Lipschitz with the published derivative bound.
    ship = Layout(table(folder / 'drive/mounts.csv'))
    dt, tolerance = .025, .10e9
    mid = dt*(np.arange(round(307./dt))+.5)
    motion = Motion(np.r_[mid, KNOTS])
    heads = .35*c.bearing_motion()[2]
    earlier = table(ARCHIVE / 'drive/reserve.csv')
    peaks, watts = [], []
    for j, row in enumerate(cases):
        label = row['isolated']
        assert label == ship.labels[-4+j] == earlier[j]['isolated']
        allocation = Allocation(ship, motion, missing=j, extra=RESERVE)
        original = continuous_limits(ship, motion, allocation, dt, heads)
        slope = original['pad_dF_GN_s']*1.e9
        half, centres, samples = dt/2., mid, allocation.pad[:len(mid)]
        i = allocation.pad.argmax()
        peak, when = allocation.pad[i], motion.t[i]
        for _ in range(16):
            # Once discarded the entire interval is below the current
            # sample plus tolerance, and the sample can only increase.
            selected = centres[samples+half*slope > peak+tolerance]
            if not len(selected):
                break
            half /= 2.
            centres = np.r_[selected-half, selected+half]
            a = Allocation(ship, Motion(centres), missing=j, extra=RESERVE)
            assert a.ferr < .01 and a.terr < 10.
            samples = a.pad
            i = samples.argmax()
            if samples[i] > peak:
                peak, when = samples[i], centres[i]
        else:
            raise AssertionError('Unresolved pad peak')
        upper = peak+tolerance
        assert 1.e9*float(row['max_pad_GN']) <= upper < 1.e9*float(row['upper_pad_GN'])
        limits = continuous_limits(ship, motion, allocation, dt, heads, pad_limit=upper)
        assert limits['throughput_PW'] < 3. and limits['peak_loss_TW'] < 9.
        watts.append(limits['intake_GW_m2']*1.e9*PAD_AREA*USABLE)
        peaks.append(peak)
        measure('Sounding', label+' isolated, 5 ms upper bound', 'GN',
                float(row['upper_pad_GN']), float(earlier[j]['upper_pad_GN']))
        measure('Sounding', label+' isolated, peak witness time', 's', when)
        measure('Sounding', label+' isolated, witnessed force', 'GN', peak/1.e9)
        measure('Sounding', label+' isolated, refined upper bound', 'GN', upper/1.e9)
    for n in (1, 2, 4, 5):
        # Bound all possible losses in the measured cell areas. Also
        # include the nominal design area at 360 m² per cell. Derating
        # is uniform to retain the same point of application.
        least = min((144-n)*360., *(t[:-n].sum() for t in tiles))
        most = max((144-n)*360., *(t[n:].sum() for t in tiles))
        lower, upper = max(peaks)/most, (max(peaks)+tolerance)/least
        power = max(watts)/least
        assert (upper < Q if n<=4 else lower > Q) and power < FLUX
        case = f'single outage and {n*360} m² lost per site'
        measure('Sounding', case+', force lower bound', 'MN/m²', lower/1.e6)
        measure('Sounding', case+', force upper bound', 'MN/m²', upper/1.e6)
        measure('Sounding', case+', electrical upper bound', 'GW/m²', power/1.e9)


def pads(fitted, bare, folder):
    # Prove the bracketing test excludes the frames. The original fixed
    # triangles and their vertices must be an unchanged prefix of M34.
    _, _, pos, tri, finish = fitted
    _, _, pre, base, paint = next(parts(bare / 'sound2.dat'))
    for x, y in ((pos, pre), (tri, base), (finish, paint)):
        assert len(x) > len(y) and np.array_equal(x[:len(y)], y)
    assert tri[len(base):].min() >= len(pre)
    active = tri[len(base):][finish[len(base):, 0] == 11]  # GRILLE
    p = pos[active].astype(float)*1000.
    projected = .5*np.cross(p[:, 1]-p[:, 0], p[:, 2]-p[:, 0])[:, 1]
    rows = table(folder / 'drive/frames.csv')
    assert len(rows) == 5
    area, tiles = [], []
    for r in rows:
        centre = [float(r[k+'_m']) for k in 'xyz']
        mask = (np.linalg.norm(p[:, 0]-centre, axis=1) < 200.) & (projected > 0.)
        assert mask.sum() == 16*9*2
        area.append(projected[mask].sum())
        assert abs(area[-1]-float(r['active_m2'])) < 1.
        local = p[mask].mean(axis=1)-centre
        col, row = np.floor(local[:, [0, 2]]/20.+[8., 4.5]).astype(int).T
        assert (col>=0).all() and (row>=0).all() and col.max()<16 and row.max()<9
        assert (np.bincount(col*9+row)==2).all()
        tile = np.bincount(col*9+row, weights=projected[mask])
        assert len(tile)==144 and abs(tile-360.).max()<.02
        tiles.append(np.sort(tile))
    assert min(area) > 51839 and abs(sum(area)-projected[projected > 0].sum()) < .001
    measure('Sounding', 'smallest live pad face in installed mesh', 'm²', min(area))
    measure('Sounding', 'smallest frame to channel lower gap', 'm',
            min(float(r['lower_gap_m']) for r in rows))
    # A uniform derating in units of one 20 m cell. Keep the resultant
    # centred. Loss of one particular corner would also change torque.
    cases = table(folder / 'drive/reserve.csv')
    force = 1.e9*max(float(r['upper_pad_GN']) for r in cases)
    power = 1.e9*max(float(r['upper_flux_GW_m2']) for r in cases)*PAD_AREA*USABLE
    assert len(cases)==4 and force/min(area)<Q and power/min(area)<FLUX
    for lost in (1, 2):
        left = min(row[:-lost].sum() for row in tiles)
        assert (force/left<Q) == (lost==1) and power/left<FLUX
        fault = f'5 ms grid, single outage and {lost*360} m² lost per site'
        measure('Sounding', fault, 'MN/m²', force/left/1.e6)
        measure('Sounding', fault, 'GW/m²', power/left/1.e9)
    refine_pads(folder, cases, tiles)


def damaged_return(values):
    # Lose one steering site and debit twice the maximum measured spar loss.
    # Treat any brake energy that misses the converter as heat aboard.
    eta = 1.-c.loss
    demand = (c.idle+c.external_heat)/c.GW
    assert values['two_spars'] < demand < values['damaged']
    deficit = 307.*(demand-values['two_spars'])*c.GW/c.TJ
    base, returned, measured = [], [], []
    for side in ('aft', 'fore'):
        for direction in ('minus', 'plus'):
            prefix = f'branch_{side}_{direction}_z_'
            cycle = values[prefix+'cycle']
            plus = values['gross']+values[prefix+'reference']+cycle
            brake = values['regen']+cycle
            heat = (plus*(1./eta-1.)+brake*c.loss)*c.PJ/c.TJ+values['cover']
            assert abs(heat-values[prefix+'heat'])<.00001
            base.append(heat+deficit)
            returned.append(eta*brake*c.PJ/c.TJ)
            measured.append(side+(' −Z' if direction=='minus' else ' +Z'))
    heat, recovery = np.array(base), np.array(returned)
    cap = values['sound_bank']
    maximum_missed = (cap-heat)/recovery
    worst = int(maximum_missed.argmin())
    measure('Sounding', 'two spar standby deficit to capture', 'TJ', deficit)
    measure('Sounding', measured[worst]+' isolated with two spar losses', 'percent return required',
            100.*(1.-maximum_missed[worst]))
    for fraction in (.010, .012):
        load = heat+fraction*recovery
        measure('Sounding', f'worst heat at {100*fraction:g}% missed return', 'TJ', load.max())
        assert load.argmax() == worst, measured
    assert .010 < maximum_missed[worst] < .012


def corner_loss():
    # Same fore -Z outage, but remove the (+X,+Z) 2 x 2 corner on each
    # of the remaining 16 x 9 pads. At 279 s no forward rings are active.
    # Use nominal cell centres and equal pressure on all remaining cells.
    m = Motion([279.])
    F, T = m.F[0], m.T[0]
    assert F[0]<0.
    shift = -4.*np.array([140., 0., 70.])/140.
    p = np.vstack([PADS[[0,1,3]], RESERVE])+shift
    area = PAD_AREA*USABLE*140./144.
    moment = T-np.cross(p.mean(axis=0), F)
    forces = F/4.+np.einsum('j,ijk->ik', moment, pad_map(p))
    # Equal, opposite, collinear corrections preserve the complete wrench.
    axis = p[2]-p[0]
    axis /= np.linalg.norm(axis)
    directed = forces.copy()
    directed[2] += 1.e9*axis
    directed[0] -= 1.e9*axis
    velocity = m.v[0]+np.cross(m.w[0], p)
    for label, load in [('usual controller', forces), ('with opposed 1 GN trim', directed)]:
        assert np.linalg.norm(load.sum(axis=0)-F) < .01
        assert np.linalg.norm(np.cross(p, load).sum(axis=0)-T) < 10.
        size = np.linalg.norm(load, axis=1)
        power = abs((load*velocity).sum(axis=1))
        power += size*(m.relative[0]+c.norm(c.omega)*np.linalg.norm(p, axis=1))
        assert (power/area/(1.-c.loss)).max()<FLUX
        assert size.argmax()==2 and (size.max()/area>Q) == (load is forces)
        measure('Sounding', '2×2 corner lost at 279 s, '+label, 'MN/m²', size.max()/area/1.e6)


def shutters():
    # Stage::station uses rx(k*TAU/24) and centres the six translating
    # layers at anchor + base * (x,r,0). Test the two ideal sector planes
    # in world coordinates. Units stay in km until the final conversion.
    F, u = np.float32, 2.**-24
    anchor = np.array([1., -4.])
    lower = np.inf
    for tier in range(3):
        for i in range(6):
            [(drive, _, p, _, _)] = parts(MESH/f'shut-{i}{tier}.dat')
            assert drive == 0
            v = p[:, 1:].astype(float)
            # The convex mix moves outwards. Allow 5 mm of inward
            # rounding over four binary32 operations on a 12.73 km range.
            start = float(F(i+.5)*F(1.944))-5.e-6
            v[:, 0] += start
            for k in range(24):
                beta = float(F(k)*F(2*pi)/F(24))
                rot = np.array([[cos(beta), -sin(beta)], [sin(beta), cos(beta)]])
                # Allow 2u absolute error in each trig value. Bound the
                # product and addition that place the stored body centre.
                extent = (abs(rot[:, 0])+2*u)*12.74
                error = u*(abs(anchor)+(2+u)*extent)
                for sign in (-1., 1.):
                    edge = k*pi/12.-sign*pi/24.
                    normal = sign*np.array([-sin(edge), cos(edge)])
                    # The lower bound is increasing in r, even including
                    # trig errors. Test the innermost allowed position.
                    assert normal@rot[:, 0]-abs(normal).sum()*2*u > .13
                    offset = (v@rot.T)@normal
                    trig = 2*u*abs(normal).sum()*abs(v).sum(axis=1)
                    lower = min(lower, (offset-trig).min()-abs(normal)@error)
    assert lower > 5.e-6
    measure('Gate', 'sector margin allowing for transform rounding', 'mm', lower*1.e6)


def exits(folder, path):
    rows = table(path)
    mounts = table(folder / 'drive/mounts.csv')
    flights = table(folder / 'flights.csv')
    lanes = table(folder / 'drive/lanes.csv')
    for key in ('needle', 'razor'):
        m, label = c.mass[key], c.ships[key]['name']
        pair = [r for r in mounts if r['hull']==key and r['detail']=='2']
        assert len(pair)==2
        centre = np.array([[float(r[k+'_m']) for k in 'xyz'] for r in pair])
        half = np.array([[0., float(r['r_y_m']), float(r['r_z_m'])] for r in pair])
        area = half[:, 1]*half[:, 2]*(4 if key=='needle' else pi)
        dims = np.array([float(c.ships[key][k]) for k in ('length', 'height', 'beam')])
        inertia = m*(dims@dims-dims**2)/12.
        charge = c.store*c.bays[key, 8]/c.bays['sound', 8]
        eta = 1-c.loss
        def heat(gain, brake):
            return m*((1./eta-1.)*gain+c.loss*brake)
        measure(label, 'room 08 at carrier density', 'GJ', charge/c.GJ)
        measure(label, 'room 09 usable heat', 'MJ', c.bank[key]/1.e6)
        fine = next(r for r in lanes if r['hull']==key and float(r['dt_s'])==.03125)
        electric = m*float(fine['peak_transport_W_kg'])/eta
        measure(label, 'sampled transport and spin at 31.25 ms', 'GW', electric/1.e9)
        measure(label, 'two-mouth transfer rating', 'GW', area.sum()*USABLE*FLUX/1.e9)
        assert electric < area.sum()*USABLE*FLUX
        for dt in (.125, .0625):
            sample = [r for r in rows if r['hull'] == key and float(r['dt_s']) == dt]
            assert [int(r['serial']) for r in sample] == list(range(c.count[key]))
            col = lambda k: np.array([float(r[k]) for r in sample])
            gain, brake, rise = (col(k+'_J_kg') for k in ('gain', 'brake', 'rise'))
            reference = next(r for r in flights if r['hull']==key and float(r['dt_s'])==dt)
            for k, a in [('sum_gain', gain.sum()), ('sum_brake', brake.sum()), ('max_gain', gain.max())]:
                assert abs(a/float(reference[k+'_J_kg'])-1.) < .00001
            unit = f'{label} {dt*1000:g} ms'
            measure(unit, 'largest rise from prior kinetic minimum', 'GJ', rise.max()*m/c.GJ)
            measure(unit, 'store exceeded even at perfect recovery', 'craft', (rise*m>charge).sum())
            measure(unit, 'largest conversion heat if local', 'MJ', heat(gain,brake).max()/1.e6)
            measure(unit, 'heat bank exceeded without cooling', 'craft', (heat(gain,brake)>c.bank[key]).sum())
            # Stress the fixed-frame result. Grant a beneficial 3% shift,
            # 103% of the unsigned reference term on the selected interval,
            # 40 seconds of tides and all the sampled peak spin energy.
            vref = c.bound(float(reference['first_s']),190.)
            gravity = 40.*c.tidal*200.e3*(float(reference['max_m_s'])+200.)
            spin = .5*inertia.max()*float(fine['turn_rad_s'])**2
            challenged = m*(.97*rise-1.03*vref*col('rise_dv_m_s')-gravity)-spin
            measure(unit, 'store exceeded with favorable allowances', 'craft', (challenged>charge).sum())
            assert challenged.max()>charge
            power = m*col('peak_abs_W_kg').max()/eta
            assert power < electric
            measure(unit, 'sampled translation alone', 'GW', power/1.e9)
            rest = col('tail_rise_J_kg')*m
            waste = heat(col('tail_gain_J_kg'), col('tail_brake_J_kg'))
            measure(unit, 'store exceeded after ribbon alone', 'craft', (rest>charge).sum())
            measure(unit, 'heat bank exceeded after ribbon alone', 'craft', (waste>c.bank[key]).sum())
            measure(unit, 'largest rise after ribbon', 'GJ', rest.max()/c.GJ)
            measure(unit, 'largest conversion heat after ribbon', 'MJ', waste.max()/1.e6)
        live = col('at_limit') > 0
        acc = np.column_stack([col('a'+j+'_m_s2') for j in 'xyz'])[live]
        check = col('check_error_m_s2')[live].max()
        net = np.linalg.norm(acc, axis=1)
        assert check < 2. and abs(net.max()-float(fine['pass_limit_m_s2'])) < .001
        assert col('serial')[live][net.argmax()] == int(fine['pass_serial'])
        measure(label, 'terminal pass survivors', 'craft', live.sum())
        measure(label, 'quartic backward difference maximum error', 'm/s²', check)
        measure(label, 'greatest one-sided terminal force', 'MN', m*net.max()/1.e6)
        measure(label, 'force over usable area at that instant', 'MN/m²', m*net.max()/(area.sum()*USABLE*1.e6))

        # Grant arbitrary reversible force anywhere in each mouth, even
        # around its edges. About the common midpoint b the maximum moment
        # on axis j is sum(Fcap_i * max distance from axis j to mouth i).
        b = centre.mean(axis=0)
        span = abs(centre-b)+half
        distance = np.sqrt((span**2).sum(axis=1, keepdims=True)-span**2)
        capacity = Q*USABLE*(area @ distance)
        rotational = inertia.max()*col('alpha_bound_rad_s2')[live, None]
        required = abs(np.cross(b, m*acc))-rotational
        ratio = required/capacity
        i, j = np.unravel_index(np.argmax(ratio), ratio.shape)
        assert ratio[i, j] > 1. and m*net.max() < Q*USABLE*area.sum()
        measure(label, 'mouth-only moment test failures', 'craft', (ratio.max(axis=1)>1.).sum())
        measure(label, 'largest moment ratio serial', 'index', col('serial')[live][i])
        measure(label, 'required moment lower bound', 'MN m about '+'XYZ'[j], required[i, j]/1.e6)
        measure(label, 'available moment upper bound', 'MN m about '+'XYZ'[j], capacity[j]/1.e6)
        # Allow the missing moment at the most helpful point of the box.
        # A free couple transmitted directly by the field evades this test.
        radius = np.linalg.norm(np.delete(abs(b)+dims*.5, j))
        outside = (required[i, j]-capacity[j])/radius
        measure(label, 'minimum outside force on that craft', 'MN', outside/1.e6)
        assert outside > 0


def main(folder, bare, path):
    old, new = figures(ARCHIVE), figures(folder)
    assert old.keys() == new.keys()
    writer.writerow(('subject', 'quantity', 'unit', 'archived_M30', 'flight_M34'))
    vals = {k: v[0] for k, v in new.items()}
    # Record every changed entry under its original J07–J11 ledger key.
    # Keep the sampling counts even when they match.
    for k in new:
        assert old[k][1] == new[k][1]
        if old[k]!=new[k] or k in ('rays', 'fit_rays', 'unbacked'):
            measure('Sounding', k, new[k][1], vals[k], old[k][0])
    for suffix, total in [('debit', 'cost'), ('heat', 'heat'), ('bus', 'rate'), ('loss', 'loss')]:
        keys = [k for k in new if k.startswith(('branch_aft_', 'branch_fore_')) and k.endswith('_'+suffix)]
        assert len(keys)==4
        for ledger in (old,new):
            assert abs(max(ledger[k][0] for k in keys)-ledger['outage_'+total][0])<1.e-7
    dim = lambda d: {r['measurement']: float(r['value']) for r in table(d/'clearance.csv')}
    fresh, earlier = dim(folder), dim(ARCHIVE)
    for k in ('aft_narrow', 'pod_stationary_gap', 'pod_launch_gap', 'pod_departure_gap', 'pod_pair_gap'):
        measure('Sounding', k, 'm', fresh[k], earlier[k])
    vals['narrow'] = fresh['aft_narrow']
    assert sqrt(2)*vals['narrow'] < vals['strip'] < sqrt(2)*vals['sweep']
    for k in ('sweep', 'narrow'):
        measure('Sounding', 'double area at '+k, 'm', sqrt(2)*fresh['aft_'+k], sqrt(2)*earlier['aft_'+k])
    channels = table(folder/'clearances.csv')
    historical = table(ARCHIVE/'clearances.csv')
    for rows in (channels, historical):
        assert len(rows)==168 and not any(int(r['obstructions']) for r in rows)
    count = lambda rows: sum(int(r['clipped_candidates']) for r in rows)
    measure('Both fleets', 'protected channel checks without intrusion', 'tests', len(channels), len(historical))
    measure('Both fleets', 'faces submitted to channel clipping', 'tests', count(channels), count(historical))
    geometry = list(parts(MESH/'sound2.dat'))
    directors(geometry, vals)
    pads(geometry[0], bare, folder)
    damaged_return(vals)
    shutters()
    rotors.survey(measure)
    exits(folder, path)
    corner_loss()


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit('qualification.py ENGINEERING_DIR BARE_MESH_DIR EXIT_CSV')
    writer = csv.writer(sys.stdout, lineterminator='\n')
    main(*(Path(p) for p in sys.argv[1:]))
