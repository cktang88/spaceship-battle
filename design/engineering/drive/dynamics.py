"""Carrier wrench, point forces and local power. SI, body axes +X bow, +Y up."""
from __future__ import annotations

from math import radians
import numpy as np

import constraints as c


# Nominal shoulder centres are buried in the swept hull. The conversion hardware
# is part of room 03. The surface cover may be at a different height.
PADS = np.array([[sx*2700., sx*90., sz*680.] for sx in (-1, 1) for sz in (-1, 1)])
RESERVE = np.array([-830., 0., 0.])
PAD_AREA = 320.*180.
USABLE = .90
Q = 5.e6
FLUX = 5.e9
ETA = 1.-c.loss
A0 = 6./28**2 * (np.array(c.p0)-2.*np.array(c.p1)+np.array(c.p2))
A1 = 6./28**2 * (np.array(c.p1)-2.*np.array(c.p2)+np.array(c.p3))
KNOTS = [0., 188., 210., 250., 257., 267., 273., 274., 279., 299., 302., 305., 307.]


def vec(*items):
    return np.stack(items, axis=-1)


def norm(a):
    return np.linalg.norm(a, axis=-1)


def dot(a, b):
    return np.sum(a*b, axis=-1)


def step(t, start, stop):
    u = np.clip((t-start)/(stop-start), 0., 1.)
    return u*u*(3.-2.*u)


def sinusoid(t, degrees, frequency):
    a = radians(degrees)
    return np.array([a*np.sin(frequency*t), a*frequency*np.cos(frequency*t),
                     -a*frequency**2*np.sin(frequency*t)])


def slew(t, degrees, start, stop):
    d = stop-start
    u = np.clip((t-start)/d, 0., 1.)
    return radians(degrees)*np.array([u*u*(3.-2.*u), 6.*u*(1.-u)/d,
                                      ((u>0) & (u<1))*(6.-12.*u)/d**2])


def attitude(t):
    """Exact angular velocity and derivative within every smooth interval."""
    r, rd, rdd = (sinusoid(t, 2.3, .029)+slew(t, 5., 188., 210.)
                  +slew(t, -15.3, 250., 274.)+slew(t, 29., 273., 305.))
    p, pd, pdd = sinusoid(t, 1.4, .022)+slew(t, -56.7, 257., 299.)
    y, yd, ydd = sinusoid(t, 1.61, .014)+slew(t, 39.61, 267., 302.)
    r -= radians(3.5)
    y += radians(.83)
    sr, sp, sy, cr, cp, cy = np.sin(r), np.sin(p), np.sin(y), np.cos(r), np.cos(p), np.cos(y)
    forward = vec(cy*cp, sp, -sy*cp)
    up = vec(sy*sr-cy*sp*cr, cp*cr, cy*sr+sy*sp*cr)
    B = np.stack([forward, up, np.cross(forward, up)], axis=1)
    w = vec(rd+sp*yd, cr*cp*yd+sr*pd, cr*pd-sr*cp*yd)
    d = cp*ydd-sp*pd*yd
    dw = vec(rdd+cp*pd*yd+sp*ydd, cr*d+sr*pdd+rd*w[:, 2], cr*pdd-sr*d-rd*w[:, 1])
    return B, w, dw


def path(t):
    """Differentiate the J11 cubic. At 279 take the right limit, at 307 the left."""
    q = np.maximum(t[:, None]-279., 0.)
    j = (A1-A0)/28.
    v = np.array(c.v0)+q*(A0+.5*q*j)
    p = np.array(c.p0)+(t[:, None]-279.)*np.array(c.v0)+q*q*(.5*A0+q*j/6.)
    return p, v, (A0+q*j)*(t[:, None]>=279.)


def relative(t, p):
    """Port velocity minus the rotating reference speed at the centre of mass."""
    a = c.n*(t[:, None]-307.)
    r = np.cos(a)*c.r0+np.sin(a)*np.array(c.V0)/c.n
    v = -c.n*np.sin(a)*c.r0+np.cos(a)*c.V0
    return v-np.cross(c.omega, r+p)


def in_body(B, x):
    return np.einsum('nij,nj->ni', B, x)


class Motion:
    def __init__(self, t):
        self.t = np.asarray(t, dtype=float)
        B, w, dw = attitude(self.t)
        p, v, a = path(self.t)
        self.B, self.w, self.v, self.p = B, w, in_body(B, v), p
        self.F = c.dry*in_body(B, a)
        self.T = c.I*dw+np.cross(w, c.I*w)
        self.alignment = np.degrees(np.arctan2(norm(self.F[:, 1:]), self.F[:, 0]))
        self.relative = norm(relative(self.t, p))
        self.central = np.maximum(dot(self.v, self.F), 0.)+np.maximum(dot(self.w, self.T), 0.)
        self.upper = norm(self.F)*self.relative+c.norm(c.omega)*norm(self.T)
        self.tide = c.dry*c.tidal*norm(p)*(norm(self.v)+self.relative)*(self.t>=279.)


def pad_map(centres):
    """Linear map from an independent moment to a minimum sum of squared loads."""
    d = centres-centres.mean(axis=0)
    S = np.trace(d.T@d)*np.eye(3)-d.T@d
    # Rows of each matrix are the force responses to unit basis moments.
    return np.cross(np.linalg.inv(S)[None, :, :], d[:, None, :])


class Layout:
    def __init__(self, records):
        mounts = [b for b in records if b['hull']=='sound' and int(b['detail'])==2]
        self.r = np.array([[float(b[k+'_m']) for k in 'xyz'] for b in mounts])
        self.A = np.array([np.pi*float(b['r_y_m'])*float(b['r_z_m']) for b in mounts])
        self.cue = np.array([float(b['pulse_s']) for b in mounts])
        self.primary = self.A > .4*self.A.max()
        self.outer_y = float(mounts[7]["r_y_m"])
        self.labels = [f"bell-{b['id']}" for b in mounts]+['aft-Z', 'aft+Z', 'fore-Z', 'fore+Z']

    def active(self, t, assist, off):
        g = step(t[:, None], self.cue, self.cue+.42)
        if not assist:
            g[:, ~self.primary] = 0.
        if off:
            g[:, np.array(off)-1] = 0.
        return g*self.A


class Allocation:
    """One feasible controller. Positive axial force goes to engaged rings.

    Equal shoulder loads carry the residual translation. A zero-sum correction
    supplies the unbalanced roll, yaw and pitch, including the stern offset.
    """
    def __init__(self, ship, motion, *, assist=False, off=(), missing=None,
                 factor=1., com=(0., 0., 0.), spill=False, fill=USABLE, extra=None, throat=1.):
        m = motion
        keep = [j for j in range(4) if j!=missing]
        centres = PADS[keep]-com
        labels = [ship.labels[len(ship.r)+j] for j in keep]
        if extra is not None:
            centres = np.vstack([centres, extra-np.asarray(com)])
            labels.append("reserve")
        stern = ship.r-com
        active = ship.active(m.t, assist, off)*throat
        budget = active.sum(axis=1)
        forward = np.maximum(m.F[:, 0], 0.)
        if spill:
            forward = np.minimum(forward, budget*fill*Q)
        if np.any((budget==0) & (forward>0)):
            raise ValueError("Requested axial force with no engaged ring")
        effective = np.divide(forward, budget, out=np.zeros_like(forward), where=budget>0)
        axial = effective[:, None]*active
        thrust = np.zeros((len(m.t), len(stern), 3))
        thrust[:, :, 0] = axial
        residual = m.F-thrust.sum(axis=1)
        moment = factor*m.T-np.cross(stern, thrust).sum(axis=1)-np.cross(centres.mean(axis=0), residual)
        extra = np.einsum('nj,ijk->nik', moment, pad_map(centres))
        pad = residual[:, None, :]/len(centres)+extra
        self.positions = np.concatenate([stern, centres])
        self.forces = np.concatenate([thrust, pad], axis=1)
        self.labels = ship.labels[:len(stern)]+labels
        self.engaged = np.concatenate([active, np.full((len(m.t), len(centres)), PAD_AREA)], axis=1)*fill
        self.magnitudes = norm(self.forces)
        self.q = self.by_area(self.magnitudes)
        self.pad = norm(pad).max(axis=1)
        self.axial = effective/fill
        self.ferr = norm(self.forces.sum(axis=1)-m.F).max()
        self.terr = norm(np.cross(self.positions, self.forces).sum(axis=1)-factor*m.T).max()
        # Independent local conversion at the equivalent force centres.
        vel = m.v[:, None, :]+np.cross(m.w[:, None, :], self.positions)
        self.power = dot(self.forces, vel)
        self.error = np.abs(self.power.sum(axis=1)-dot(m.v, m.F)-factor*dot(m.w, m.T)).max()
        self.local = np.maximum(self.power, 0.).sum(axis=1)
        self.back = np.maximum(-self.power, 0.).sum(axis=1)
        self.reference = self.magnitudes*(m.relative[:, None]+c.norm(c.omega)*norm(self.positions))
        self.rated = (np.abs(self.power)+self.reference)/ETA
        self.flux = self.by_area(self.rated)
        self.loss = c.loss*(np.maximum(self.power, 0.)/ETA+np.maximum(-self.power, 0.)+self.reference/ETA)

    def by_area(self, x):
        return np.divide(x, self.engaged, out=np.zeros_like(x), where=self.engaged>0)


def derivative_limits(a, f, ramps):
    # Angle, first three derivatives in radians and seconds. Bounds apply on
    # both sides of a step endpoint. A jump in acceleration is treated separately.
    return np.radians([abs(a)*f**k+[0., 1.5, 6., 12.][k]*sum(abs(v)/span**k for v, span in ramps)
                       for k in (1, 2, 3)])


def continuous_limits(ship, m, a, dt, heads, pad_limit=None):
    """Cover unsampled peaks of the nominal schedule by derivative bounds.

    The input times contain midpoints of a uniform grid through capture.
    All angular acceleration breaks and the two velocity joins are grid edges.
    Include exact left and right limits as available. Treat the five engagement
    intervals separately, using a common maximum derivative for interpolation.
    """
    if any(abs(t/dt-round(t/dt))>1.e-9 for t in KNOTS):
        raise ArithmeticError("Step straddles an angular acceleration break")
    half = dt/2.
    r, ar, br = derivative_limits(2.3, .029, [(5., 22.), (15.3, 24.), (29., 32.)])
    p, ap, bp = derivative_limits(1.4, .022, [(56.7, 42.)])
    y, ay, by = derivative_limits(1.61, .014, [(39.61, 35.)])
    # Inertial w = yaw rate * Y + pitch rate * Ry Z + roll rate * Ry Rz X.
    alpha = ar+ap+ay+p*y+r*(p+y)
    beta = br+bp+by+2.*(ap*y+ar*(p+y))+p*(ay+y*y)+r*(ay+ap+(y+p)**2)
    w = norm(m.w).max()+alpha*half
    # T_body = I w' + w x I w. In body axes |w''| <= beta + w*alpha.
    dT = max(c.I)*(beta+3.*w*alpha)
    pads = a.positions[len(ship.r):]
    L = max(np.linalg.norm(g, 2) for g in pad_map(pads))
    offset = norm(pads.mean(axis=0))
    rho = norm(ship.r[:, 1:]).max()
    R = max(norm(ship.r).max(), norm(pads).max())
    U = max(c.norm(c.v0), c.norm(c.v3), 3.*c.norm(c.sub(c.p2, c.p1))/28.)
    site = max(map(c.norm, [c.p0, c.p1, c.p2, c.p3]))
    rel = c.bound(279., 307., site)
    drel = c.n**2*c.R+c.norm(c.omega)*(c.norm(c.V0)+U)
    speed = max(U+rel, c.norm(c.v0)+c.bound(0., 279., c.norm(c.coast(0.)[0])))
    end = np.sort(ship.cue[ship.primary]+.42)
    if np.min(np.diff(end))<=.42:
        raise ArithmeticError("Overlapping primary ramp slopes")
    t = np.r_[279., end, 307.]
    phases = Motion(t)
    area = ship.active(t, False, ()).sum(axis=1)
    # x-positive projection and its complementary projection are 1-Lipschitz.
    # c = area-weighted centroid. |dc/dt| <= 2 rho sum |Ai'| / sum Ai.
    pad_slope, ring_slope, q_ring = L*dT, 0., 0.
    for i in range(len(t)-1):
        F = max(norm(phases.F[i:i+2]))
        dF = c.dry*norm(A1-A0)/28.+w*F
        G = min(F, max(0., phases.F[i, 0]+dF*(t[i+1]-t[i])))
        if not area[i] and G>0.:
            raise ArithmeticError("No axial capacity during onset")
        q_ring = max(q_ring, G/(USABLE*area[i]) if G else 0.)
        ratio = ship.A.max()*1.5/.42/area[i] if G and i<len(t)-2 else 0.
        d_ring = dF+2.*G*ratio
        ring_slope = max(ring_slope, d_ring)
        pad_slope = max(pad_slope, dF/len(pads)+L*(dT+rho*d_ring+offset*dF))
    pad = a.pad.max()+pad_slope*half if pad_limit is None else pad_limit
    q_pad = pad/(USABLE*PAD_AREA)
    # Ring work depends only on the X component of local velocity.
    flux = max(q_ring*(speed+w*rho), q_pad*(speed+w*norm(pads).max()))
    flux = (flux+max(q_ring, q_pad)*c.norm(c.omega)*R)/ETA
    # Bound the sum of absolute port-frame powers and all unsigned reference
    # corrections. The derivative of |z| is bounded a.e. by the norm of z'.
    accel = max(norm(A0), norm(A1))
    dP = ((4.*pad_slope+ring_slope)*(speed+w*R+c.norm(c.omega)*R)
          +(4.*pad+c.dry*accel)*(accel+w*U+alpha*R+drel))
    tide = c.dry*c.tidal*site*(U+rel)
    through = ((np.abs(a.power)+a.reference).sum(axis=1).max()+half*dP+heads+tide)/ETA
    return {"w_rad_s": w, "alpha_rad_s2": alpha, "beta_rad_s3": beta, "body_dT_Nm_s": dT,
            "pad_operator_per_m": L, "pad_dF_GN_s": pad_slope/1e9, "pad_force_GN": pad/1e9,
            "ring_MN_m2": q_ring/1e6, "pad_density_MN_m2": q_pad/1e6, "intake_GW_m2": flux/1e9,
            "throughput_PW": through/1e15, "peak_loss_TW": c.loss*through/1e12}
