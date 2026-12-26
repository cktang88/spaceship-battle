#!/usr/bin/env python3
"""Convert the launch probe's missing-hit marker to explicit empty cells.

Input is the output of 'check offset' built from ../sightlines.cpp. The raw
probe in ../lens.inl starts each reverse ray 310 m outward from the sampled
point and limits travel to 800 m, with the first 10 mm skipped in trace.hpp.
A miss says that the tested interval was empty. It supplies no wall distance.
"""
import csv
import io
from pathlib import Path
import sys

OUT=Path(__file__).resolve().parent/'Standoff.csv'


def normalize(rows):
    expected={(kind,i) for kind,n in [('needle',24),('pod',16)] for i in range(n)}
    buff=io.StringIO()
    w=csv.writer(buff,lineterminator='\n')
    w.writerow(['type','slot','model_time_s','release_normal_m','hull_surface_m',
                'mesh_min_shift_m','box_min_shift_m','mesh_worst_age_s',
                'box_worst_age_s','mesh_hit','box_hit','tested_inward_m'])
    misses={'needle':0,'pod':0}
    for r in rows:
        kind=r['type']
        expected.remove((kind,int(r['slot'])))
        def shift(key):
            value=float(r[key])
            if value==-1.e12:
                return ''
            assert -490.01<=value<=310.01
            return r[key]
        skin=r['hull_surface_m'] if float(r['hull_surface_m'])!=-1.e12 else ''
        mesh=shift('mesh_min_shift_m')
        box=shift('box_min_shift_m')
        misses[kind]+=int(not (mesh or box))
        w.writerow([kind,r['slot'],r['model_time_s'],r['old_normal_m'],skin,mesh,box,
                    r['mesh_worst_age_s'] if mesh else '',
                    r['box_worst_age_s'] if box else '',
                    int(bool(mesh)),int(bool(box)),490])
    assert not expected
    print('Slots with no backing in either sample',misses)
    return buff.getvalue()


def main():
    result=normalize(csv.DictReader(sys.stdin))
    if '--check' in sys.argv:
        assert OUT.read_text()==result
    else:
        OUT.write_text(result)


if __name__=='__main__':
    main()
