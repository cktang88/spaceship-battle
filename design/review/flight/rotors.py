"""Full rotation bounds on the fitted launch ships and Compact wheels."""
import numpy as np

from mesh import MESH, parts


def swept_box(part):
    # Full circles enclose both continuous spins and limited yaw.
    _, joint, vertices, _, _ = part
    a = joint[:3].astype(float)
    a /= np.linalg.norm(a)
    pivot = joint[3:6].astype(float)*1000.
    p = vertices.astype(float)*1000.-pivot
    axial = np.outer(p@a, a)
    r = np.linalg.norm(p-axial, axis=1)
    reach = np.outer(r, np.sqrt(np.maximum(0., 1.-a*a)))
    return pivot+(axial-reach).min(axis=0), pivot+(axial+reach).max(axis=0)


def channel_gap(name, part):
    # Round outwards from the full gallery::blue and ::red boxes, before
    # reducing them for the clip test. Continue past the muzzle to infinity.
    a, b = swept_box(part)
    if name=='sound':
        return max(0., a[0]-839., -2376.-b[0], a[1]+27., -122.-b[1])
    return max(0., 495.-b[0], a[2]-162., -162.-b[2], 751.99-max(abs(a[1]),abs(b[1])))


def inner_radius(triangles):
    # Distance from the spin axis to a projected triangle. The origin is
    # either inside, or its closest point lies on one of the edges.
    a = triangles[:, :, 1:]
    d = np.roll(a, -1, axis=1)-a
    cross = a[:, :, 0]*d[:, :, 1]-a[:, :, 1]*d[:, :, 0]
    inside = (cross.min(axis=1)>0.) | (cross.max(axis=1)<0.)
    t = np.clip(-(a*d).sum(axis=2)/np.maximum(1.e-30, (d*d).sum(axis=2)), 0., 1.)
    nearest = a+t[:, :, None]*d
    return np.where(inside, 0., np.linalg.norm(nearest, axis=2).min(axis=1))


def clip(polygon, x, side):
    if not len(polygon):
        return []
    out, a = [], polygon[-1]
    for b in polygon:
        if (side*(b[0]-x)<0)!=(side*(a[0]-x)<0):
            out.append(a+(b-a)*((x-a[0])/(b[0]-a[0])))
        if side*(b[0]-x)>=0:
            out.append(b)
        a = b
    return out


def fixed_gap(fixed, lo, hi, radius):
    # Inflate a solid cylinder enclosing every wheel angle by g both
    # axially and radially. If still empty this proves at least g clearance.
    # First reject faces whose boxes or whole projections clear by 10 m.
    x = fixed[(fixed[:, :, 0].max(axis=1)>=lo-10.) & (fixed[:, :, 0].min(axis=1)<=hi+10.)]
    radial = inner_radius(x)-radius
    x, radial = x[radial<=10.], radial[radial<=10.]
    start = lo-x[:, :, 0].max(axis=1)
    stop = x[:, :, 0].min(axis=1)-hi
    lower = np.maximum(radial, np.maximum(start, stop))

    def hits(g):
        facets = []
        for t in x[lower<=g]:
            p = clip(clip(t, lo-g, 1), hi+g, -1)
            for i in range(1,len(p)-1):
                facets.append([p[0], p[i], p[i+1]])
        return bool(facets) and inner_radius(np.array(facets)).min()<=radius+g

    if hits(0.):
        return 0.
    a, b = 0., 10.
    for _ in range(16):
        mid = (a+b)/2.
        if hits(mid):
            b = mid
        else:
            a = mid
    return max(0., a-.001)


def proxy_crossing(rotors, edge, face):
    # A strict segment/triangle witness at zero clock. A missing witness
    # after a rebuild cannot establish clearance on its own.
    one, two = rotors
    p, q = one[2][one[3][edge,1:]].astype(float)
    a, b, c = two[2][two[3][face]].astype(float)
    t, u, v = np.linalg.solve(np.column_stack((q-p,a-b,a-c)), a-p)
    return min(t,1.-t,u,v,1.-u-v)>.05


def survey(measure):
    for hull, count in [('sound',6), ('judge',4)]:
        for lod in (1,2):
            _, *moving = parts(MESH/f'{hull}{lod}.dat')
            assert len(moving)==count
            gap = min(channel_gap(hull, p) for p in moving)-.001
            assert gap>32.
            measure('Sounding' if hull=='sound' else 'Assize',
                    f'moving hardware to launch corridor lower gap at tier {lod}', 'm', gap)

    for hull, label, edge, face in [('judge','Assize',1087,1074),
                                    ('writ','Writ',1170,1151),
                                    ('thorn','Harrow',1242,1223)]:
        _, *mid = parts(MESH/f'{hull}1.dat')
        measure(label, 'known tier 1 crossing at zero clock', 'witness',
                int(proxy_crossing(mid[-2:], edge, face)))
        base, *moving = parts(MESH/f'{hull}2.dat')
        fixed = base[2][base[3]].astype(float)*1000.
        bounds, margins = [], []
        for drive, joint, p, _, _ in moving[-2:]:
            assert drive in (1,2) and np.array_equal(joint[:3],[1,0,0]) and not joint[4:6].any()
            v = p.astype(float)*1000.
            lo, hi = v[:,0].min(), v[:,0].max()
            radius = np.linalg.norm(v[:,1:],axis=1).max()
            bounds.append((lo,hi))
            margins.append(fixed_gap(fixed, lo, hi, radius))
        for p in moving[:-2]:
            assert swept_box(p)[1][0] < bounds[0][0]-1.
        separation = bounds[1][0]-bounds[0][1]
        assert separation>4.7 and min(margins)>.5
        measure(label, 'wheel pair axial separation at tier 2', 'm', separation)
        measure(label, 'wheels to fixed hull lower gap at tier 2', 'm', min(margins))
