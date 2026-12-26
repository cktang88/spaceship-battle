#!/usr/bin/env python3
"""Audit the three fitted tiers. Also used by the independent Gannet probes."""
import csv
import filecmp
import io
import os
from pathlib import Path
import sys

import numpy as np

ROOT=Path(__file__).resolve().parents[2]
MESH=Path(os.environ.get('TARE_MESH_DIR','workshop/meshes'))
OUT=Path(__file__).resolve().parent


def parts(path):
    # Linux cache layout in src/trace.hpp. Positions are already in km.
    with path.open('rb') as f:
        def read(dtype,n):
            a=np.fromfile(f,dtype,count=n)
            assert len(a)==n
            return a
        def array(dtype,width):
            count=int(read('<u4',1)[0])
            return read(dtype,count*width).reshape(count,width)
        scale=read('<f4',6)
        assert np.isfinite(scale).all() and np.all(scale[:3]>0)
        count=int(read('<u4',1)[0])
        assert 0<count<=32
        for i in range(count):
            drive=int(read('<u4',1)[0])
            assert 0<=drive<=6
            joint=read('<f4',7)
            assert np.isfinite(joint).all()
            pos=array('<f4',3)
            tri=array('<u4',3)
            paint=array('<u2',2)
            assert np.isfinite(pos).all() and len(tri)==len(paint)
            if len(tri):
                assert tri.max()<len(pos) and paint[:,0].max()<28
            yield drive,joint,pos,tri,paint
        assert not f.read(1)


def load(path):
    for drive,_,pos,tri,paint in parts(path):
        yield drive,pos,tri,paint


def compare(previous):
    """Check the M30 to M34 refit, including the motion metadata."""
    names = sorted(p.name for p in MESH.glob('*.dat'))
    assert len(names) == 84 and names == sorted(p.name for p in previous.glob('*.dat'))
    changed, additions, shifts = [], {}, []
    for name in names:
        old, new = previous/name, MESH/name
        if filecmp.cmp(old, new, shallow=False):
            continue
        changed.append(name)
        with old.open('rb') as a, new.open('rb') as b:
            # Fitting transform and part count.
            assert a.read(28) == b.read(28), name
        for i, (a, b) in enumerate(zip(parts(old), parts(new), strict=True)):
            assert a[0] == b[0] and a[1].tobytes() == b[1].tobytes(), (name, i)
            if len(a[3]) != len(b[3]):
                additions[name, i] = len(b[3])-len(a[3])
            else:
                assert np.array_equal(a[3], b[3]) and np.array_equal(a[4], b[4]), (name, i)
                delta = np.abs(a[2].astype(float)-b[2]).max(initial=0.)*1.e6
                shifts.append((delta, name, i))
    print('Changed files', len(changed), *changed)
    print('Additional triangles by part', additions)
    print('Largest coordinate change at fixed topology (mm, file, part)', max(shifts))
    assert len(changed) == 23 and max(shifts)[0] < 27.001
    assert additions == {('sound2.dat', 0): 66928,
                         ('sound2.dat', 1): 35757, ('sound2.dat', 3): 35756}


def survey(path):
    parts=joints=vertices=triangles=flat=0
    lo=np.full(3,np.inf)
    hi=-lo
    for drive,p,t,paint in load(path):
        if len(p):
            lo=np.minimum(lo,p.min(axis=0))
            hi=np.maximum(hi,p.max(axis=0))
        parts+=1
        joints+=drive!=0
        vertices+=len(p)
        triangles+=len(t)
        for block in range(0,len(t),32768):
            pts=p[t[block:block+32768]].astype('f8')
            n=np.cross(pts[:,1]-pts[:,0],pts[:,2]-pts[:,0])
            zeros=np.flatnonzero(np.all(n==0,axis=1))
            if len(zeros) and len(zeros)<=3 and path.stem[:-1] not in ('rock','hail','shepherd','visitor'):
                for k in zeros:
                    print('Collapsed triangle',path.stem,'part',parts-1,'index',block+k,'paint',paint[block+k,0])
                    print('  corner positions [m]',pts[k]*1000)
            flat+=len(zeros)
    assert np.isfinite(hi).all()
    return {'hull':path.stem[:-1],'detail':int(path.stem[-1]),
            'vertices':vertices,'triangles':triangles,'parts':parts,'joints':joints,
            'zero_area':flat,**{k:f'{v:.3f}' for k,v in zip(('length','height','beam'),(hi-lo)*1000)}}


def main():
    rows=[survey(path) for path in sorted(MESH.glob('*[012].dat'))]
    with (ROOT/'models/Manifest.csv').open() as f:
        glbs={r['file'].split('.')[0]:r for r in csv.DictReader(f)}
    with (ROOT/'plans/fleet.csv').open() as f:
        spec={r['key']:r for r in csv.DictReader(f)}
    assert len(rows)==84 and len(glbs)==12 and len(spec)==11
    for level in range(3):
        tier=[r for r in rows if r['detail']==level]
        assert len(tier)==28
        print(f'Tier {level} vertices {sum(r["vertices"] for r in tier)}, '
              f'triangles {sum(r["triangles"] for r in tier)}.')
        for r in tier:
            h=r['hull']
            if r['zero_area']:
                print(h,level,'collapsed triangles',r['zero_area'])
            if h in glbs:
                # The fitted Assize has a single collapsed triangle on
                # the fixed part. Record the defect instead of hiding it.
                assert r['zero_area']<=int((h,level)==('judge',2))
                if level==2:
                    assert all(int(glbs[h][k])==r[k] for k in ('triangles','parts','joints'))
            if h in spec:
                for key in ('length','height','beam'):
                    assert abs(float(r[key])-float(spec[h][key]))<=.002,(h,level,key,r[key],spec[h][key])
    buf=io.StringIO()
    writer=csv.DictWriter(buf,fieldnames=list(rows[0]),lineterminator='\n')
    writer.writeheader()
    writer.writerows(rows)
    path=OUT/'Meshes.csv'
    if '--check' in sys.argv:
        assert path.read_text()==buf.getvalue()
    else:
        path.write_text(buf.getvalue())


if __name__=='__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--compare':
        compare(Path(sys.argv[2]))
    elif sys.argv[1:] in ([], ['--check']):
        main()
    else:
        sys.exit('mesh.py [--check | --compare PREVIOUS_MESH_DIR]')
