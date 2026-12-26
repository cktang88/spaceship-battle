"""Check the finite carrier store against the photographed control envelope.

No credit is taken for dumping any of the pulse heat before the latch.
A wattage from the survey is a capacity. When there is excess capacity
only the hidden infrared portion needs to throttle.
"""
import csv
from math import log2, isclose
from pathlib import Path
from sys import argv

root = Path(__file__).resolve().parents[2]
with (root / 'engineering/results.csv').open() as f:
    figures = {r['key']:float(r['value']) for r in csv.DictReader(f)}

def smooth(z):
    z = min(1, max(0, z))
    return z*z*(3-2*z)

def active(t):
    return smooth((t-132)/46)*smooth((251-t)/32)

def kelvin(u):
    return 715+605*u/.42 if u < .42 else 1320+250*(u-.42)/1.1

def check(idle, peak, *, power=None, pulse=None, bank=None):
    if power is None:
        power = figures['cool']
    if pulse is None:
        pulse = figures['installed_heat']
    if bank is None:
        bank = figures['sound_bank']

    def capacity(t):
        drive = idle+(peak-idle)*active(t)
        return power*(kelvin(drive)/1320)**4

    dt = .01
    values = [capacity((i+.5)*dt) for i in range(round(307/dt))]
    base = 206
    net = sum(base-q for q in values)*dt/1000
    penalty = sum(max(0, base-q) for q in values)*dt/1000
    heat = pulse+penalty
    print(f'{idle:.3f}…{peak:.3f} gives {kelvin(idle):.2f}…{kelvin(peak):.2f} K, '
          f'minimum {min(values):.2f} GW, mean {sum(values)/len(values):.2f} GW')
    print(f'Standby demand minus full cooling {net:+.2f} TJ, '
          f'load without surplus credit {heat:.2f} TJ, headroom {bank-heat:.2f} TJ')
    return heat

def illuminated():
    # Two independent first-hit runs include material that is deliberately
    # outside the thermal ledger, e.g. sidewalls and accessory grilles.
    # Separate direct escape to space from radiation returned to the ship.
    with (root / 'engineering/first_hit.csv').open() as f:
        samples=[r for r in csv.DictReader(f) if r['hull']=='sound']
    assert len(samples)==2
    for temp in (1320,kelvin(.50)):
        hot=.88*5.670374419e-8*temp**4
        cold=.88*5.670374419e-8*(temp-260)**4
        for r in samples:
            area=(float(r['radiator'])+float(r['furnace']))/1e6
            bars=float(r['grille'])/1e6
            glowing=(area*hot+bars*cold)/1000
            print(f'Dry hull run {r["run"]}, {temp:.2f} K. Hot {area:.4f} km², '
                  f'cooler grille {bars:.4f} km², grey total {glowing:.2f} GW, '
                  f'{206-glowing:.2f} GW left to reject.')
            assert glowing<206

def balance():
    # Only broad-face land between the six bars of each slat, and the twenty
    # proud bars on each aft grille, use the hot RADIATOR shader. For a safe
    # upper bound allow these windows to see the full outward hemisphere.
    with (root / 'engineering/areas.csv').open() as f:
        parts = {r['surface']:float(r['gross_km2']) for r in csv.DictReader(f)
                 if r['hull']=='sound'}
    visible = parts['slat_in']*(9*23)/(10*29)*(1-.52*.95)+parts['aft_grille']*.52*.95
    full = figures['fitted_low']
    capacity = figures['cool']
    assert isclose(1.e-3*full*.88*5.670374419e-8*(1320**4-3**4),capacity,rel_tol=1.e-8)
    for t,load in [(1320,206),(1320,213),(kelvin(.5),206)]:
        peak = capacity*(t/1320)**4
        windows = peak*visible/full
        fraction = load/peak
        low = (load-windows)/(peak-windows)
        assert 0 < low < fraction < 1
        print(f'{t:.2f} K, {load} GW, capacity {peak:.3f} GW, visible gross area '
              f'{visible:.5f} km², windows at most {windows:.3f} GW, '
              f'total fraction {100*fraction:.2f}%, concealed fraction '
              f'{100*low:.2f}…{100*fraction:.2f}%')

if __name__ == '__main__':
    if len(argv)==3:
        check(float(argv[1]),float(argv[2]))
    else:
        print('Historical control test with the earlier surface survey')
        assert check(.14,.50,power=217.71,pulse=84.63,bank=106.25)>106.25
        print('Installed inventory from',root/'engineering/results.csv')
        assert check(.14,.50)>figures['sound_bank']
        heat=check(.42,.50)
        assert isclose(heat,figures['installed_heat'],rel_tol=1.e-8)
        assert isclose(figures['sound_bank']-heat,figures['margin'],rel_tol=1.e-8)
        assert isclose(check(.42,.50,power=figures['damaged']),heat)
        print('Constant nominal temperature with two maximum spar losses')
        assert isclose(check(.42,.42,power=figures['two_spars']),figures['hurt_twice'],rel_tol=1.e-8)
        balance()
        illuminated()

    for exposure in (.571,1,1.29):
        # ISO 100 reflected light calibration K = 12.5, assume 18% camera grey
        # on the linear camera plane. A 165 degree shutter integrates for 165/8640 s.
        L=.18*8625/exposure
        ev=log2(L*100/12.5)
        N=(2**ev*165/8640)**.5
        print(f'E={exposure:.3f} maps grey {L:.1f} cd/m² to EV100 {ev:.2f}, T/{N:.1f} at 165°')
