#!/usr/bin/env python3
"""Build or check the optional Compact wheel cache against a read-only M34."""
import argparse
import csv
from hashlib import sha256
import io
from math import floor
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

import numpy as np

from mesh import MESH, parts, survey
from rotors import channel_gap, fixed_gap, proxy_crossing, swept_box


HERE = Path(__file__).resolve().parent
M34 = '0f021185ed62ef3d9130dbc4887bd91425135b762cc376211f67ffb211cc5327'
WITNESSES = {'judge1.dat': (1087, 1074), 'thorn1.dat': (1242, 1223), 'writ1.dat': (1170, 1151)}


def manifest(folder):
    with (HERE/'Meshes.csv').open() as f:
        names = {r['hull']+r['detail']+'.dat' for r in csv.DictReader(f)}
    if len(names)!=84 or names!={p.name for p in folder.glob('*.dat')}:
        sys.exit(f'Expected the 84 flight meshes in {folder}')
    records = {}
    for name in sorted(names):
        digest = sha256()
        with (folder/name).open('rb') as f:
            while block := f.read(1024*1024):
                digest.update(block)
        records[name] = digest.hexdigest()
    return records


def digest(records, suffix='.dat'):
    lines = ''.join(f'{v}  {k}\n' for k, v in records.items() if k.endswith(suffix))
    return sha256(lines.encode('ascii')).hexdigest()


def clearance(source, target):
    # Work entirely from the two serialized meshes. No nominal bore
    # dimensions or unscaled construction coordinates enter the gap test.
    with source.open('rb') as a, target.open('rb') as b:
        assert a.read(28)==b.read(28), target.name
    old, new = list(parts(source)), list(parts(target))
    for i, (a,b) in enumerate(zip(old, new, strict=True)):
        assert a[0]==b[0] and np.array_equal(a[1], b[1])
        if i:
            assert np.array_equal(a[3], b[3]) and np.array_equal(a[4], b[4])
            if i<len(old)-2:
                assert np.array_equal(a[2], b[2])
    witness = WITNESSES[target.name]
    assert proxy_crossing(old[-2:], *witness)
    assert not proxy_crossing(new[-2:], *witness)
    assert new[0][0]==0
    fixed = new[0][2][new[0][3]].astype(float)*1000.
    limits, gaps = [], []
    scale = np.fromfile(source, '<f4', count=3).astype(float)
    for j, expected_drive in ((-2,1),(-1,2)):
        drive, joint, p, _, _ = new[j]
        assert drive==expected_drive and np.array_equal(joint[:3], [1,0,0]) and not joint[4:6].any()
        # Preserve forward stations and verify the circular transverse fit.
        original = old[j][2]
        front = original[:,0]>=joint[3]
        assert np.array_equal(p[front,:2], original[front,:2])
        v = p.astype(float)*1000.
        r = np.linalg.norm(v[:,1:], axis=1)
        expected = np.linalg.norm(original[:,1:]*[1.,scale[1]/scale[2]], axis=1)*1000.
        assert abs(r-expected).max()<.001
        lo, hi = v[:,0].min(), v[:,0].max()
        limits.append((lo,hi))
        gaps.append(fixed_gap(fixed, lo, hi, r.max()))
    pair = limits[1][0]-limits[0][1]
    assert pair>4.9 and min(gaps)>.68
    for part in new[1:-2]:
        assert swept_box(part)[1][0] < limits[0][0]-1.
    if target.name=='judge1.dat':
        assert min(channel_gap('judge', p) for p in new[1:])-.001>78.
    return tuple(f'{floor(1000*g)/1000:.3f}' for g in (pair, min(gaps)))


def audit(src, dst, before, after):
    changed = {k for k in before if before[k]!=after[k]}
    assert changed==set(WITNESSES), changed
    table = io.StringIO()
    out = csv.writer(table, lineterminator='\n')
    out.writerow(('file','m34_sha256','repair_sha256','vertices','triangles',
                  'wheel_separation_m','fixed_clearance_lower_m'))
    for name in WITNESSES:
        a, b = survey(src/name), survey(dst/name)
        assert b['zero_area']==0
        assert all(a[k]==b[k] for k in ('parts','joints','length','height','beam'))
        gaps = clearance(src/name, dst/name)
        out.writerow((name,before[name],after[name],b['vertices'],b['triangles'],*gaps))
    print('Original', digest(before), file=sys.stderr)
    print('Repaired', digest(after), file=sys.stderr)
    print('Unchanged fine tier', digest(after,'2.dat'), file=sys.stderr)
    return table.getvalue()


def build(binary, src, dst, before):
    dst.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dst.parent) as work:
        stage = Path(work)/'meshes'
        stage.mkdir()
        process = subprocess.run([binary.resolve(), stage],
                                 env=dict(os.environ, TARE_MESH_DIR=str(src)))
        if process.returncode:
            sys.exit('The wheel tool rejected this input. Leave the original cache intact.')
        assert {p.name for p in stage.iterdir()}==set(WITNESSES)
        for name in before.keys()-WITNESSES.keys():
            shutil.copyfile(src/name, stage/name)
        after = manifest(stage)
        report = audit(src, stage, before, after)
        if dst.exists() and any(dst.iterdir()):
            if manifest(dst)!=after:
                sys.exit(f'Existing cache differs at {dst}. Choose a new WHEEL_DIR.')
        else:
            stage.rename(dst)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--build', type=Path, metavar='EXECUTABLE')
    mode.add_argument('--check', action='store_true', help='require the published hashes')
    mode.add_argument('--measure', action='store_true', help='audit a local build and print CSV')
    parser.add_argument('--output', type=Path, default=Path('workshop/wheels/meshes'))
    args = parser.parse_args()
    src, dst = MESH.resolve(), args.output.resolve()
    if src.is_relative_to(dst) or dst.is_relative_to(src):
        sys.exit('Select separate input and output directories.')
    before = manifest(src)
    if args.build:
        report = build(args.build, src, dst, before)
    else:
        report = audit(src, dst, before, manifest(dst))
    if args.measure:
        sys.stdout.write(report)
        return
    if digest(before)!=M34 or report!=(HERE/'WheelProxies.csv').read_text():
        if args.check:
            sys.exit('The cache differs from the published M34 wheel comparison.')
        print('Local geometry passed. The binary hashes differ from the published build.')
    else:
        print('Published hashes and clearance bounds match.')
    print('Three revised meshes and 81 unchanged files in', dst)


if __name__=='__main__':
    if not __debug__:
        sys.exit('Enable Python assertions for the wheel audit.')
    main()
