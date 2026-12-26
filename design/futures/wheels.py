#!/usr/bin/env python3
"""Endpoint angular-momentum budget for delaying the four-jet handover.
Python 3.10+, standard library. Run with --check for a read-only comparison.
"""
import csv, io, sys
from pathlib import Path

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parents[1]/'src'))
import constraints as c

def bounds():
    # A deliberately generous mass limit. Relative motion adds angular
    # momentum to the reference dry inertia, which remains unchanged.
    allowance=c.bays['sound',3]
    assert abs(allowance-337315531)<1.
    begin=267.29+7*.748+.254+1.2
    h0=c.attitude(begin)[3]
    for stop in [276.,279.]:
        delta=c.norm(c.sub(c.attitude(stop)[3],h0))
        for initial in ['parked','arbitrary']:
            # If H1-H0=-delta, then max(|H0|,|H1|) >= delta/2.
            peak=delta/(1 if initial=='parked' else 2)
            for radius in [100.,200.,1000.]:
                speed=peak/(allowance*radius)
                kinetic=.5*allowance*speed**2
                assert abs(peak**2/(2*radius**2*allowance)-kinetic)<kinetic*1e-12
                yield dict(begin_s=begin,stop_s=stop,initial=initial,
                           dry_momentum_change_PNms=delta/1e15,max_radius_m=radius,
                           rotor_limit_t=allowance/1000,min_peak_speed_km_s=speed/1000,
                           min_peak_kinetic_PJ=kinetic/1e15,thin_ring_min_tension_MJ_kg=speed**2/1e6)

def main():
    out=io.StringIO()
    data=list(bounds())
    writer=csv.DictWriter(out,list(data[0]),lineterminator='\n')
    writer.writeheader()
    for row in data:
        writer.writerow({k:f'{v:.6f}' if isinstance(v,float) else v for k,v in row.items()})
    target=HERE/'wheels.csv'
    if '--check' in sys.argv:
        assert target.read_text(encoding='utf-8')==out.getvalue()
    else:
        target.write_text(out.getvalue(),encoding='utf-8')
    print(out.getvalue())
if __name__=='__main__':
    main()
