#!/usr/bin/env python3
"""Connect independently measured hull and ship-frame bounds to actual drawn webs."""
from collections import Counter
import csv
from pathlib import Path
import sys


def rows(path):
    with Path(path).open() as f:
        return list(csv.DictReader(f))


def verify(prisms, webs, actual):
    with Path(actual).open() as f:
        model = Counter((h, int(i), *(float(q) for q in v)) for h, i, *v in csv.reader(f))
    assert sum(model.values()) == 29
    faces = rows(webs)
    survey = rows(prisms)
    for tier in (2, 1, 0):
        got = Counter(
            (s['name'], int(s['seam']), *(float(s[k]) for k in ('centre_y', 'centre_z', 'height', 'beam')))
            for s in survey if int(s['tier']) == tier)
        assert got == model, (tier, got - model, model - got)
    assert len(faces) == 40 and len(survey) == 87
    for s in survey:
        assert float(s['allowance_m']) > .1 and float(s['margin_m']) > .1
        assert int(s['parity_rays']) >= 5
        if not int(s['closed']):
            assert s['name'] == 'sound' or (s['name'] in {'writ', 'thorn'} and
                                           s['tier'] in {'1', '2'} and s['seam'] in {'3', '4'})
    count = Counter((h, i) for h, i, *_ in model.elements())
    seen = set()
    for f in faces:
        key = f['hull'], int(f['seam'])
        assert count[key] == int(f['bays'])
        assert int(f['faces']) > 0 and int(f['escapes']) == 0
        assert float(f['bounds_error_m']) <= 0 and float(f['min_recess_m']) > .001
        seen.add((*key, int(f['side'])))
    assert seen == {(*k, side) for k in count for side in (1, -1)}
    print('Checked', len(survey), 'prisms including', sum(int(s['closed']) for s in survey),
          'closed components. Web triangles', sum(int(f['faces']) for f in faces))
    print('hull,margin_m,allowance_m,min_recess_m')
    for name in sorted({k[0] for k in count}):
        frames = [s for s in survey if s['name'] == name]
        print(name, min(float(s['margin_m']) for s in frames),
              min(float(s['allowance_m']) for s in frames),
              min(float(f['min_recess_m']) for f in faces if f['hull'] == name), sep=',')


if __name__ == '__main__':
    verify(*sys.argv[1:])

