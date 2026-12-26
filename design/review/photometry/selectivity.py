"""Two-temperature counterexample for an apparently dark radiator.

Requires the same offline CIE observer and MUSCLES sample as design/physics.
Every coefficient below is a hypothetical requirement, not a measured material.
No heat from the optical screen is credited to the main working face.
"""
import csv
from math import exp,expm1,pi,sqrt
from pathlib import Path
import sys
import numpy as np
D=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(D/'physics'))
from photometry import SIGMA,XYZ_TO_RGB,blackbody,read_data

def short_fraction(T,microns):
    # Integral of x^3 / (exp(x)-1), x = hc/(lambda*kT), from the
    # cutoff up to infinity. Integrate each positive exponential directly.
    x=.01438776877/(microns*1.e-6*T)
    return 15/pi**4*sum(
        exp(-n*x)*(x**3/n+3*x*x/n**2+6*x/n**3+6/n**4)
        for n in range(1,401))

def bands(T):
    optical=short_fraction(T,.83)
    upper=short_fraction(T,8)
    return optical,upper-optical,1-upper

def main():
    with (D/'engineering/results.csv').open() as f:
        c={r['key']:float(r['value']) for r in csv.DictReader(f)}
    ref=read_data(Path('workshop/transport'),False)
    cie=np.loadtxt('workshop/transport/cie.csv',delimiter=',')
    sed=np.frombuffer(ref['eps.fits'],dtype='>f8,>f8,>f8,>f8,>f8,>f8,>i2,>f8,>f8,>i4,>f8,>f8,>f8',
                      offset=4*2880,count=54996)
    w=(sed['f2']-sed['f1'])*sed['f11']
    nm=sed['f0']/10
    optical=w[nm<830].sum()
    visual=w[(nm>=380)&(nm<780)].sum()
    mid=w[(nm>=830)&(nm<8000)].sum()
    omitted=1-w.sum()
    assert abs(w.sum()-1)<.007 and 5490 < nm[-1] < 5500
    print(f'Star below 0.83 and through 5.5 μm, then missing flux: {optical:.6f}, {mid:.6f}, {omitted:.6f}')
    print(f'Stellar energy in 380–780 nm: {visual:.6f}. With absorptance .8 there, '
          f'even a perfect mirror elsewhere absorbs {visual*.8:.5f} of the total.')
    # All effective coefficients are hemispherical. Assume no angular
    # selectivity in this example. An ideal notch is an explicit limit.
    hot_eps=.99
    mid_trans=.985
    mid_abs=.001
    long_abs=.92
    assert 0 < mid_trans+mid_abs < 1
    # The working face has a short-wave return mirror and a long-wave
    # mirror, plus an emitting middle. First crossing only. Re-reflection
    # can add output, so omitting it gives a lower bound.
    for T in (916.66667,1320,1338.181818,1570):
        optical_t,medium,long_t=bands(T)
        flux=SIGMA*T**4
        effective=hot_eps*mid_trans*medium
        required=.88/medium
        print(f'{T:.2f} K   optical {optical_t:.7f}   passband {medium:.7f}   '
              f'long {long_t:.7f}   required product {required:.6f}   '
              f'delivered epsilon ≥ {effective:.6f}   '
              f'visible if grey {blackbody(cie,T)[1]*.88:.3f} cd/m²')
        if T>=1320:
            assert effective>=.88
        else:
            assert effective<.88
    # Rejection rating is possible only on the intended hot circuit.
    # A screen also has to reject what it absorbs. Assume perfectly
    # reflecting hot-face stops outside the passband. Across each side of
    # a passive screen the maximum mid-band irradiation from nonstellar
    # sources at or below Th is bounded by the blackbody exitance at Th.
    # In the short band bound the outward scene by that same blackbody.
    # The back mirror can at most return the screen's own short and long
    # radiation there. Omit inward cooling of the screen altogether.
    # Neighbours must be cold screens or equally filtered components in
    # the >8 μm band. An unfiltered neighbouring hot actuator needs a
    # separate allowance. Local peaks beyond a bank mean are not covered.
    Tmask=810.
    clamped_view=.48
    allow=500.  # Extra absorbed W/m², including conduction and local lights.
    long_out=long_abs*SIGMA*Tmask**4*bands(Tmask)[2]
    screen_cool=clamped_view*long_out
    raw=blackbody(cie,Tmask)[1]
    step=expm1(np.log(65537.)/1023.)/256.*8625.
    print(f'Cold screen ≤ {raw:.6f} cd/m². Luminance of one log code '
          f'at E=1 is {step:.6f} cd/m².')
    # Use the brightest channel, even allowing wavelength-dependent
    # absorptance to remove all negative spectral contributions in RGB.
    X=(cie[:,1:]@XYZ_TO_RGB.T).clip(0)
    weighted=np.column_stack((cie[:,0],X))
    maximum=max(blackbody(weighted,Tmask))
    print(f'Max clamped channel in camera units at E=1.52 equals {maximum*1.52/step:.5f} of one code.')
    assert maximum*1.52<step/2
    # This bound is for all masked faces on Sounding with an assumed
    # common thermal link. Areas are direct escape areas, not projected
    # silhouettes. Take every visibly hot window out of the exposed area.
    inboard=c['broad_gross']/2
    windows=inboard*9*23/(10*29)*(1-.52*.95)+c['grille_gross']*.52*.95
    minimum_view=(c['fitted_low']-windows)/(c['total_gross']-windows)
    assert minimum_view>clamped_view
    print(f'Sounding mask-bank view ≥ {minimum_view:.5f} using gross windows.')
    for Th in (1338.181818,1570):
        optical_t,medium,_=bands(Th)
        irradiance=SIGMA*Th**4
        mid_load=2*mid_abs*irradiance*medium
        optical_load=optical_t*irradiance
        # Take the full direct stellar irradiance, regardless of orientation.
        load=mid_load+optical_load+c['solar_high']+allow
        print(f'{Th:.2f} K   absorption budget {load:.2f} W/m²   '
              f'long-wave escape {screen_cool:.2f} W/m²   '
              f'required cold view {load/long_out:.4f}')
        if Th<1400:
            assert screen_cool>load
        else:
            # The hottest Weir is a separate case. Its shoulder is
            # exposed to the sky, but the masked sub-area is not surveyed
            # separately. Report its required fraction without asserting it.
            visible=c['weir_gross']*.52*.95
            weave=(c['weir_low']-visible)/(c['weir_gross']-visible)
            deficit=max(0,load-weave*long_out)
            excess=deficit*11 # W/m² × 11 s
            print(f'Weir stress excess {excess:.2f} J/m² over 11 s, '
                  f'{deficit/1e3*c["weir_gross"]:.3f} GW across all ten rectangles.')
            # An independent, harsher transient starts 50 K below this limit.
            # Ignore all cooling and apply full power for 11 s on both shoulders.
            rated=700.  # J per kg K, assumed
            stored=load*11
            need=stored/(Tmask-760)
            tonnes=need*c['weir_gross']*1e3/rated
            assert need<rated
            print(f'Complete cooling failure over 11 s: store {stored:.1f} J/m², '
                  f'need {need:.2f} J/(m² K), {tonnes:.1f} t for both shoulders.')
            print(f'Weir equivalent minimum after subtracting all visible bars {weave:.4f}')
    # A near-opaque hot panel is not a low-absorptance solar cover by
    # default. Keep the two populations separate and stress projected area.
    gross=c['total_gross']
    box=c['sun_limit']*1.1
    remaining=(.35*box-gross)/(box-gross)
    worst=c['solar_high']*(gross+.35*(box-gross))/1000
    print(f'Even with every named hot face normal to the star, other '
          f'projected surfaces need alpha ≤ {remaining:.4f} to retain '
          f'a worst-box mean of .35. At .35 elsewhere, the revised worst '
          f'direct absorption is {worst:.4f} GW, leaving {6-worst:.4f} GW.')
    assert worst<6
    # A different test on the actual dry hull. For a uniformly chosen
    # incidence direction, exposure_m2 = 4 times mean projected silhouette.
    with (D/'engineering/first_hit.csv').open() as f:
        sample=[r for r in csv.DictReader(f) if r['hull']=='sound']
    assert len(sample)==2
    silhouette=sum(float(r['exposure_m2']) for r in sample)/8e6
    print(f'Mean projected dry silhouette {silhouette:.4f} km². At the hot-star '
          f'irradiance and complete absorption, {silhouette*c["solar_high"]/1000:.4f} GW '
          'averaged over orientation.')
    # Incident energy from the rest of the sky is uncertain. Bound the five
    # fitted diffuse sources in src/radiometry.inl by allowing each its own
    # best orientation on the full box. Assume reflected daylight keeps the
    # efficacy of the key. This is a sensitivity test, since clouds and ice
    # can change the spectrum and there is no planetary thermal map.
    yard=np.array([[.0103691,.0120335,.0129155],[.0039250,.0034317,.0029301],
                   [.0073434,.0060973,.0049833],[.0070169,.0058043,.0047279],
                   [.0054475,.0041831,.0031721]])
    lux=yard.sum(axis=0)@np.array([.2126,.7152,.0722])*pi*8625
    reflected=lux/86.2*box/1000
    # A uniform Lambertian planet with apparent radius asin(1/2.49).
    # Charge every watt entering the effective silhouette as absorbed.
    # Unlike one plane pointing at the centre, this all-direction bound
    # spends the maximum projected silhouette at every sky direction.
    # Use solid angle divided by pi without another cosine of incidence.
    disk_factor=2*(1-sqrt(1-1/2.49**2))
    room=6-worst-reflected
    critical=(room*1000/(box*disk_factor*SIGMA))**.25
    print(f'Yard sum {lux:.2f} lx equivalent to {reflected:.4f} GW reflected. '
          f'Allowing a uniform thermal disk, crossover at {critical:.2f} K.')
    for temp in (170,200,230,250):
        planet=box*disk_factor*SIGMA*temp**4/1000
        total=worst+planet+reflected
        print(f'{temp} K planet, infrared {planet:.4f} GW, total {total:.4f} GW. '
              f'{6-total:+.4f} GW left for all other loads.')

if __name__=='__main__':
    main()
