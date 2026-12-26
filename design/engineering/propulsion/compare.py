#!/usr/bin/env python3
"""Free-exhaust alternatives to the final 28 seconds of acceleration.

Run from the project root. Distance m, speed m/s, mass kg, time seconds.
Purely translational, vehicle frame, ideal collimation. No gimbal loads,
recoil torque control, reserve, threat losses, plume, tank, stage or PPU mass.
Fuel is *added* to the final dry mass. No electrical power is recovered
from exhaust after it leaves. The advanced rows are counterfactuals.
"""
import csv,sys,math
from pathlib import Path
import numpy as np
D=Path(__file__).resolve().parent
sys.path[:0]=[str(D.parents[2]/"src"),str(D.parent/"drive")]
import constraints as c
from dynamics import path, attitude
TW=1e12; PW=1e15; PJ=1e15; TJ=1e12; MT=1e9
S=c.dry; RES=c.bays["sound",5]; E=c.store; P=c.CARRIER_PEAK; H=c.bank["sound"]
U0=3401*c.g
ETA=U0*40e-6/2     # rounded Table 3 F/P, gives 0.66704. Does not include PPU loss.
N=2**15; T=28.; dt=T/N
t=np.linspace(279.,307.,N+1)
pos,v,acc=path(t)
g=np.linalg.norm(acc,axis=1)
def cumul(y):
    return np.r_[0.,np.cumsum((y[1:]+y[:-1])*.5*dt)]
def integral(y):return float(cumul(y)[-1])
dv=cumul(g); Dv=dv[-1]; S2=integral(g*g)
F=S*g.max()
MAXAREA=c.width*c.height
A0=math.pi*(.36/2)**2   # active diameter, not the engine envelope
q0=.330/A0
def output(filename,rows):
    with open(D/(filename+".csv"),"w") as stream:
        w=csv.DictWriter(stream,fieldnames=rows[0],lineterminator='\n')
        w.writeheader()
        for r in rows:w.writerow({k:('%.10g'%v if isinstance(v,(float,np.floating)) else v) for k,v in r.items()})
def read_area():
    with open(D.parent/'drive/mounts.csv') as f:
        circles=[r for r in csv.DictReader(f) if r['hull']=='sound' and int(r['detail'])==2]
    assert len(circles)==11
    return sum(math.pi*float(r['r_y_m'])*float(r['r_z_m']) for r in circles if int(r['id'])>=7)
def trial(name,u,eta,ld='',tag='conditional',power=True):
    # Specific impulse held constant. d|v| is the norm of the acceleration
    # times dt and includes continuous re-vectoring. Units nonrelativistic.
    m=S*np.exp((Dv-dv)/u)
    jet=.5*m*g*u
    peak=float(max(jet))
    energy=.5*(m[0]-S)*u**2
    assert abs(integral(jet)/energy-1)<3e-7
    assert abs((m[-1]-S)/S)<1e-12
    return dict(engine=name,model=tag,v_km_s=u/1000,prop_Mt=(m[0]-S)/MT,
        jet_PJ=energy/PJ,jet_PW=peak/PW,efficiency=eta if power else '',
        input_PJ=(energy/eta/PJ if power else ''),input_PW=(peak/eta/PW if power else ''),
        nonjet_PJ=(energy*(1/eta-1)/PJ if power else ''),throughput_t_s=max(m*g/u)/1000,
        min_active_km2=(max(m*g)/ld/1e6 if ld else ''),q_N_m2=ld)
def constant_exhaust():
    return [
     trial('Chemical vacuum reference',452*c.g,1,tag='C87 speed only',power=False),
     trial('Nuclear thermal upper case',910*c.g,1,tag='C95 speed only',power=False),
     trial('AdvNEXT point 2B',U0,ETA,q0,'P01 test scaled'),
     trial('20x beam current density',U0,ETA,20*q0,'unchanged velocity and efficiency'),
     trial('20x exhaust speed',20*U0,ETA,20*q0,'same particles per area per second'),
     trial('20x both speed and current',20*U0,ETA,400*q0,'8000x power per area'),
     trial('400x speed',400*U0,.99,400*q0,'same mass flux and 99% kinetic conversion'),
     trial('Variable plasma fixed slow point',Dv/math.log1p(RES/S),.9999,5e6,'fictional 5 MPa high-throughput drive'),
     trial('Direct product jet',1e6,.99,tag='arbitrary 1000 km/s and 99% efficiency'),
     trial('Ion ferry',U0,.95,q0,'95% kinetic conversion with same beam current')]
def optimal(extra,upper_peak=None):
    # q = 1/m, q' = a²/(2Pjet). For fixed ∆q, the Cauchy bound is
    # saturated by Pjet ∝ |a|. The minimum peak instead uses constant Pjet.
    dq=1/S-1/(S+extra)
    k=Dv/(2*dq)
    if upper_peak is None: p=k*g
    else:
        if upper_peak<S2/(2*dq):return None
        lo,hi=k,max(k,upper_peak/g.min())*1.001
        for _ in range(65):
            val=.5*(lo+hi)
            if integral(g*g/(2*np.minimum(g*val,upper_peak)))>dq:lo=val
            else:hi=val
        p=np.minimum(g*hi,upper_peak)
    mass=1/(1/(S+extra)+cumul(g*g/(2*p)))
    u=2*p/mass/g
    assert abs(mass[-1]/S-1)<1.e-10
    assert abs(integral(g/u)/math.log1p(extra/S)-1)<1.e-7
    return p,mass,u
def bounds():
    out=[]
    for ratio in [.1,.25,.5,1.,2.,4.,10.,20.,S/RES,2*S/RES,10*S/RES]:
        extra=ratio*RES
        dq=1/S-1/(S+extra)
        e=Dv*Dv/(2*dq); p=S2/(2*dq)
        energy,m,u=optimal(extra)
        assert abs(integral(energy)/e-1)<2e-11
        flat,_,_=optimal(extra,upper_peak=p*(1+1e-10))
        assert abs(np.max(flat)/p-1)<1e-8
        out.append(dict(added_vaults=ratio,added_Mt=extra/MT,pre_dive_Mt=(S+extra)/MT,
                minimum_jet_PJ=e/PJ,peak_at_minimum_PW=max(energy)/PW,
                minimum_peak_PW=p/PW,energy_at_flat_peak_PJ=p*T/PJ,
                v_low_at_minimum_km_s=min(u)/1000,v_high_at_minimum_km_s=max(u)/1000,
                eta_whole_bank=e/(e+H),eta_ten_percent_bank=e/(e+.1*H)))
    return out
def schedule():
    p,m,u=optimal(RES)
    B,_,_=attitude(t)
    ax=np.sum(B[:,0,:]*acc,axis=1)
    angles=np.rad2deg(np.arccos(np.clip(ax/g,-1,1)))
    result=[]
    for a in [0,5,10,20,30,45,60,80,90,95,100,105,110,120,135,150,180]:
        bad=angles>a
        # If the stern is a cone of possible vectors, the Euclidean distance
        # to that cone bounds the separate side/reverse force required.
        extra=S*g*np.sin(np.deg2rad(np.clip(angles-a,0,90)))
        result.append(dict(half_cone_deg=a,outside_s=integral(bad.astype(float)),
            max_outside_GN=max(extra)/1e9,at_second=t[np.argmax(extra)],
            auxiliary_impulse_GNs=integral(extra)/1e9))
    output('steering',result)
    out=[]
    for i in range(0,N+1,128):
        out.append(dict(second=t[i],acceleration_m_s2=g[i],angle_deg=angles[i],
            axial_GN=ax[i]*S/1e9,orthogonal_GN=np.linalg.norm(acc[i]-ax[i]*B[i,0])*S/1e9,
            best_jet_PW=p[i]/PW,moving_mass_Mt=m[i]/MT,best_speed_km_s=u[i]/1000))
    output('samples',out)
    return angles
def progress():
    out=[]
    p,m,u=optimal(RES)
    energy=integral(p);peak=max(p)
    # A 20x multiplier on a storage vessel and pulse switch is not a 20x
    # improvement of jet efficiency or of the reactor. Keep all explicit.
    for factor in [1.,2.,10.,19.,20.,21.,40.,100.,400.,1000.]:
        for eta in [.67,.95,.99,.999,.9999,.99999,1.]:
            waste=energy*(1/eta-1)
            ok=[energy/eta<=E*factor,peak/eta<=P*factor,waste<=H]
            out.append(dict(store_and_bus_multiple=factor,jet_fraction=eta,store_PJ=E*factor/PJ,
                input_PJ=energy/eta/PJ,bus_PW=P*factor/PW,input_peak_PW=peak/eta/PW,
                nonjet_TJ=waste/TJ,whole_bank_TJ=H/TJ,retained_limit=min(1,H/waste) if waste else 1.,
                energy_pass=int(ok[0]),peak_pass=int(ok[1]),hot_pass=int(ok[2]),
                combined_if_all_loss_local=int(all(ok))))
    output('switches',out)
    rows=[]
    U=U0;diam=.36
    for line in c.read('design/log/designs.csv'):
        y=int(line['year']);power=float(line['electricMW'])*1e6;mass=float(line['tonnes'])*1e3
        # An explicit unbounded curve for comparison, not a prediction.
        for label,cycle in [('static',None),('20x by 2300',274/math.log2(20)),
                            ('400x by 2300',274/math.log2(400)),('double per decade',10)]:
            x=1 if cycle is None else 2**((y-2026)/cycle)
            # Density here affects area, never power. Keep F/P constant.
            thrust=power*40.e-6
            rows.append(dict(year=y,curve=label,beam_density_multiple=x,
                peak_reference_MW=power/1e6,thrust_N=thrust,active_m2=thrust/(x*q0),
                acceleration_m_s2=thrust/mass,days_to_payload_impulse=Dv*mass/thrust/86400,
                W_per_kg=power/mass))
    output('growth',rows)
def main():
    area=read_area()
    jets=constant_exhaust()
    output("jets",jets)
    limits=bounds()
    output("frontier",limits)
    angles=schedule()
    progress()
    # Absolute rest-energy depletion for an ideal photon rocket from the
    # relativistic rocket equation for collimated light. Use Dv as the
    # low-speed integrated proper-velocity demand. Difference < 1e-10.
    beam=F*c.c/2
    photon=math.expm1(Dv/c.c)*S*c.c**2
    p,m,u=optimal(RES)
    e=integral(p)
    values=dict(dry_kg=S,added_kg=RES,integral_dv=Dv,endpoint_dv=np.linalg.norm(v[-1]-v[0]),
        peak_N=F,peak_acceleration=max(g),max_angle_deg=max(angles),min_angle_deg=min(angles),
        active_five_m2=area,transom_box_m2=MAXAREA,beam_density_N_m2=q0,
        required_density_factor=F/(area*q0),required_at_20x=F/(area*20*q0),
        bare_ion_acceleration_at_plant=c.rated*40e-6/S,ideal_ion_efficiency=ETA,
        beam_incident_W=beam,beam_intensity_all_five_W_m2=beam/area,
        beam_max_absorption_whole_bank=H/(.5*c.c*S*Dv),photon_J=photon,
        photon_peak_W=F*c.c,
        jet_VAULT_minimum_J=e,jet_VAULT_best_peak_W=max(p),
        jet_VAULT_minimum_peak_W=S2/(2*(1/S-1/(S+RES))),
        jet_VAULT_load_min=F/area,jet_VAULT_heat_budget=H,
        jet_VAULT_efficiency=e/(e+H),jet_VAULT_daily_charge_hr=e/c.rated/3600,
        jet_minimum_any_fuel_J=.5*S*Dv**2,
        jet_minimum_any_fuel_W=.5*S*S2,extra_kg_for_24PJ=S*S*Dv**2/(2*E-S*Dv**2),
        additional_vault_time_s_for_plant=e/c.rated,
        mass_equivalent_kg=e/c.c**2)
    assert max(angles)>90 and max(angles)<120 and F>2.38e12
    assert min(u)>2e4 and max(u)<3e4 and .9997<e/(e+H)<1
    assert all(r['jet_PJ']>e/PJ for r in jets if r['prop_Mt']<=RES/MT)
    output('numbers',[dict(key=k,value=v) for k,v in values.items()])
    print('Tests passed. ∫a dt %.5f m/s. Ideal jet %.5f PJ. Peak %.5f PW. Gross aperture %.1f m².'%(Dv,e/PJ,max(p)/PW,area))
if __name__=='__main__':main()
