#!/usr/bin/env python3
"""Stress-test the four-jet alternative before and during the dive.
Requires the same NumPy and SciPy environment as the turn study.
Dry rigid body, fixed pad centres, instant feed with no stored internal
momentum or finite transit, ideal local jets. No outside torque or pickup.
"""
from pathlib import Path
import sys, math, csv, io
import numpy as np
from scipy.optimize import minimize

HERE=Path(__file__).resolve().parent
DRIVE=HERE.parent/'engineering/drive'
sys.path[:0]=[str(HERE.parents[1]/'src'),str(DRIVE)]
import dynamics as d
M=float(d.c.dry)
R=float(d.c.bays['sound',5])
A=math.hypot(2700.,90.)
D=680.
L=math.hypot(A,D)
ETA=.99
E=np.array([2700.,90.,0])/A
N=np.array([-90.,2700.,0])/A
PADS=d.PADS
G=np.concatenate((np.tile(np.eye(3),(4,1,1)),np.cross(np.eye(3)[None,:,:],PADS[:,None,:]/L)),axis=1)
H=np.einsum('ijk,ilk->ijl',G,G)
with (DRIVE/'sizing.csv').open() as f:
    limit={r['quantity']:float(r['value']) for r in csv.DictReader(f)}
DOT_T=limit['bound_body_dT']*1.000001
DOT_A=(d.norm(d.A1-d.A0)/28+limit['bound_w']*max(d.norm(d.A0),d.norm(d.A1)))*1.000001
assert M==48e9 and R==1686577653. and d.c.rated==1.28e12
assert L>2785 and all(abs(d.norm(p)-L)<1e-9 for p in PADS)
assert all(abs(p@N)<1e-10 for p in PADS)
assert all(abs(abs(p@E)-A)<1e-8 and abs(abs(p[2])-D)<1e-9 for p in PADS)

def matrix(q):
    return 1.-(q@H*q).sum(axis=-1)
def slope(q):
    return -2*q@H

def dual(step=.25):
    # A solver proposes a set of directions. The inequality uses only
    # feasibility after renormalization. No optimality is assumed.
    t=279+step*(np.arange(round(28/step))+.5)
    g=d.Motion(t)
    u=g.F/d.norm(g.F)[:,None]
    targets=np.c_[u,g.T/(d.norm(g.F)*(1+R/M)*L)[:,None]]
    out=[]
    for v in targets:
        start=np.r_[v[:3],np.zeros(3)]
        opt=minimize(lambda q:-v@q,start,jac=lambda q:-v,method='SLSQP',
                        constraints={'type':'ineq','fun':matrix,'jac':slope},
                        options={'ftol':1e-10})
        q=opt.x
        worst=d.norm(q[:3]+np.cross(q[3:],PADS/L)).max()
        q=q/(max(1.,worst)*(1+1.e-9))
        assert matrix(q).min()>0 and d.norm(q[:3])<=1
        out.append(q)
    return np.array(out)

def certify(turn,dt):
    # Every interval midpoint uses both a conservative generalized
    # acceleration value and a derivative bound. Midpoints never straddle
    # any angular-acceleration break. Units m/s and seconds.
    bins=len(turn)
    width=28/bins
    n=round(width/dt)
    assert abs(n*dt-width)<1e-10
    for knot in d.KNOTS:
        assert abs(knot/dt-round(knot/dt))<1e-6
    t=279+dt*(np.arange(bins*n)+.5)
    m=d.Motion(t)
    s,z=np.hsplit(np.repeat(turn,n,axis=0),2)
    top=d.dot(z,m.T)/L
    # Positive contribution is divided by the largest possible mass,
    # negative by the smallest. No fixed exhaust-speed schedule is assumed.
    combined=d.dot(s,m.F)/M+np.where(top>=0,top/(M+R),top/M)
    raw=d.norm(m.F)/M
    # Another valid dual is always s = unit(a), z = 0 at the midpoint.
    better=combined>raw
    estimate=dt*np.maximum(raw,combined).sum()
    # For an interval of width h, integral |t-mid| dt is h²/4.
    margin=(dt**2/4)*(len(t)*DOT_A+DOT_T*d.norm(z[better]).sum()/(L*M))
    return estimate,margin

def early(start,dt):
    if start==279.:
        return 0.,0.
    count=round((279-start)/dt)
    assert abs(count*dt-279+start)<1e-8
    t=start+dt*(np.arange(count)+.5)
    motion=d.Motion(t)
    assert d.norm(motion.F).max()==0
    tau=motion.T
    lateral=np.maximum(np.abs(tau@E)/D,np.abs(tau[:,2])/A)
    planar=np.abs(tau@N)/L
    # All linear combinations are defined in body axes. The max of
    # diagonal maps with largest entry 1/D is 1/D Lipschitz.
    estimate=np.hypot(lateral,planar).sum()*dt/(M+R)
    margin=count*dt**2/4*DOT_T/(D*(M+R))
    return estimate,margin

def candidate(start,dt):
    # Keep the explicit zero-mean, least-squared correction of the original
    # four-jet comparison. This particular allocation need not be optimal.
    count=round((307-start)/dt)
    t=start+dt*(np.arange(count)+.5)
    m=d.Motion(t)
    g=m.F/M
    trim=np.einsum('nj,ijk->nik',m.T,d.pad_map(PADS))
    mass=np.full(count,float(M+R))
    for _ in range(10):
        jets=mass[:,None,None]*g[:,None,:]/4+trim
        force=d.norm(jets).sum(axis=1)
        share=force/force.sum()
        new=M+R*(1-np.cumsum(share)+share/2)
        err=np.max(abs(new-mass))
        mass=new
    assert err<.1
    assert np.abs(jets.sum(axis=1)-g*mass[:,None]).max()<5.
    assert np.abs(np.cross(PADS,jets).sum(axis=1)-m.T).max()<10.
    speed=dt*force.sum()/R
    area=d.PAD_AREA*d.USABLE*2.5
    power=force.max()*speed/2
    return dict(fixed_input_PJ=.5*R*speed**2/ETA/1e15,
                fixed_speed_km_s=speed/1e3,
                fixed_total_peak_PW=power/1e15,
                fixed_peak_GW_m2=d.norm(jets).max()*speed/(2*area*1e9))

def rows():
    # Greater precision without requiring fully dense optimization.
    duals=dual()
    dt=.000125
    value,err=certify(duals,dt)
    earlier,err2=certify(duals,2*dt)
    assert abs(value-earlier)<2e-5 and err<err2
    last=267.29+.748*7+.254
    assert abs(last+1.2-273.98)<1e-8
    for t in [267.,272.78,273.,273.98,274.,275.,276.,277.,278.,279.]:
        spin=.5*np.sum(d.c.I*d.Motion(np.array([t])).w**2)/1e15
        v,e=early(t,dt)
        x=value+v
        y=err+e
        low=(x-y)**2/(2*(1/M-1/(M+R)))/1e15
        supplied=480.+d.c.rated*(307.-t)/1e15
        load=low/ETA
        measured=candidate(t,.002)
        check=candidate(t,.001)
        assert abs(check['fixed_input_PJ']-measured['fixed_input_PJ'])<.0002
        if t==279.:
            assert abs(check['fixed_input_PJ']-468.825010/.99)<.00001
        if t==273.98:
            assert load>supplied and low<480.
            assert load-supplied<spin
            assert check['fixed_input_PJ']>supplied+spin
        if t==276.:
            assert check['fixed_input_PJ']<480.
        assert check['fixed_input_PJ']>load
        yield dict(first_s=t,pre_dive_metric_m_s=v,dive_metric_m_s=value,error_allowance_m_s=y,
                   minimum_directed_PJ=low,minimum_99pct_PJ=load,
                   store_plus_plant_PJ=supplied,short_by_PJ=load-supplied,initial_spin_PJ=spin,
                   floor_efficiency_pct=100*low/supplied,**check)

def main():
    data=list(rows())
    stream=io.StringIO()
    w=csv.DictWriter(stream,list(data[0]),lineterminator='\n')
    w.writeheader()
    for x in data:
        w.writerow({k:f'{v:.6f}' for k,v in x.items()})
    path=HERE/'shoulder.csv'
    if '--check' in sys.argv:
        with path.open() as inp:
            ref=list(csv.DictReader(inp))
        assert list(ref[0])==list(data[0]) and len(ref)==len(data)
        for old,new in zip(ref,data):
            # Different feasible directions can move the bound slightly.
            for k,v in new.items():
                assert abs(float(old[k])-v)<.002,(k,old[k],v)
    else:
        path.write_text(stream.getvalue(),encoding='utf-8')
    print(stream.getvalue())
if __name__=='__main__':
    main()
