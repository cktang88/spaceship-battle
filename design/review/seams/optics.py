#!/usr/bin/env python3
"""Separate open-corner evidence from the camera test in shot 24."""
import csv
from pathlib import Path
import sys


def read(path):
    with Path(path).open() as f:
        return list(csv.DictReader(f))


def total(rows, name):
    return sum(int(row[name]) for row in rows)


def evaluate(corners, fitted):
    probes = read(corners)
    glow = read(fitted)
    assert len(probes) == 87
    assert len(glow) == 6
    assert all(int(v['rays']) == int(v['probes']) * 2054 for v in probes)
    assert total(probes, 'probes') == 783
    assert {(v['tier'], v['side']) for v in glow} == {
        (str(t), str(s)) for t in range(3) for s in (1, -1)}
    for v in glow:
        n = int(v['hot_faces'])
        assert n > 0 and int(v['eyes_tested']) == 64
        assert int(v['omni_rays']) == n * 512
        assert int(v['eye_rays']) == n * 4 * 64
    # Every observed problem must have a focused follow-up below.
    unexpected = [v for v in probes if int(v['escaped']) and
                  (v['hull'], v['seam']) != ('writ', '4')]
    print('Open-corner paths', total(probes, 'escaped'), 'of', total(probes, 'rays'))
    print('Restored face paths', total(glow, 'escapes'), 'of', total(glow, 'omni_rays'))
    print('Restored camera paths', total(glow, 'eye_visible'), 'of', total(glow, 'eye_rays'))
    if unexpected:
        raise RuntimeError(f'Additional follow-up required for {unexpected}')
    if total(glow, 'eye_visible'):
        raise RuntimeError('A hot face is visible before opening. Inspect the reported tier.')


if __name__ == '__main__':
    evaluate(*sys.argv[1:])
