#!/usr/bin/env python3
"""Repeat the decal attachment and emission area checks on the flight mesh.

The stored positions are km. Convert to metres before differencing in double
precision. No production normal, shadow bias or paint-layer assumptions are
used by the inward rays. Run on the Linux scene cache with NumPy.
"""
import csv
import io
import sys

import numpy as np

from mesh import MESH, OUT, load
ORANGE,FROST,BLUE,INK=9,14,19,6


def hull(tier):
    (drive,pos,tri,paint),=load(MESH/f'needle{tier}.dat')
    assert drive==0
    pos=pos.astype('f8')*1000
    assert np.allclose(pos.max(0)-pos.min(0),[38,9,26],atol=2.e-5,rtol=0)
    return pos[tri],paint


def nearest(p,d,tri,ids):
    # Möller–Trumbore with a two-sided surface. Exclude a micron of
    # numerical self-bracketing while retaining the previous 58–72 mm gap.
    a=tri[ids,0]
    u=tri[ids,1]-a
    v=tri[ids,2]-a
    proj=np.cross(d,v)
    det=np.einsum('ij,ij->i',u,proj)
    ok=np.abs(det)>1.e-14
    inv=np.divide(1.,det,where=ok,out=np.zeros_like(det))
    q=p-a
    w1=np.einsum('ij,ij->i',q,proj)*inv
    r=np.cross(q,u)
    w2=(r@d)*inv
    length=np.einsum('ij,ij->i',r,v)*inv
    ok&=(w1>=-1.e-8)&(w2>=-1.e-8)&(w1+w2<=1.00000001)&(length>1.e-6)
    if not ok.any():
        raise ValueError(f'No backing within test patch at {p}')
    k=np.argmin(np.where(ok,length,np.inf))
    return int(ids[k]),float(length[k])


def examine(tier):
    t,col=hull(tier)
    n=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])
    a=np.linalg.norm(n,axis=1)/2
    assert a.min()>0
    m,tint=col.T
    emit=(m==BLUE)
    z=np.abs(t[emit,:,2])
    y=t[emit,:,1]
    # The bounding rectangle is the active opening, including empty space.
    opening=2*np.ptp(z)*np.ptp(y)
    assert abs(opening-21.75)<1.e-4
    lands=a[emit].sum()
    # Both 72 mm horizontal strips span |y+0.36| = .798….870 m.
    # The shader gain there is .09 + .91 smoothstep(.85,.59,offset).
    # Integrate the cubic over the bright end. All the vertical strips
    # are within 0.590 m of the centre. Hold electrical phase fixed.
    low=np.abs(y+.36).min(1)
    high=np.abs(y+.36).max(1)
    rails=low>.7
    assert np.allclose(low[rails],.798) and np.allclose(high[rails],.87)
    assert np.max(high[~rails])<.59
    rarea=a[emit][rails].sum()
    assert abs(rarea-1.8)<1.e-5
    u=(.850-.798)/(.850-.590)
    taper=.09+.91*(.850-.590)*(u**3-.5*u**4)/(.870-.798)
    effective=lands-rarea*(1-taper)
    # Keep the combined returning width of the comb constant even when
    # each distant facet represents six 7 mm guides.
    assert abs(lands-(1.8+2*.504*1.061))<2.e-5
    assert abs(effective-1.274075)<2.e-5
    print(f'Tier {tier}   {len(t)} triangles   {opening:.5f} m² openings   '
          f'{lands:.5f} m² luminous lands   {100*lands/opening:.3f}%   '
          f'{effective:.5f} m² at centre brightness')
    if tier==0:
        assert not np.any((m==ORANGE)|(m==FROST))
        return []
    # The yard stencil, the cross and the orange witness are separate
    # non-coplanar features. Identify them by their baked paint and tint.
    tip=(m==FROST)&(tint==int(.69*32768))
    label=(m==FROST)&(tint==int(.59*32768))
    stripe=(m==ORANGE)&(tint==int(.7*32768))
    assert (tip.sum(),label.sum(),stripe.sum())==(8,20,4)
    # The two adjacent dark strokes sit beside the orange paint on each
    # side, and would be missed by a test of high-contrast marks alone.
    edges=np.zeros(len(t),dtype=bool)
    for i in np.flatnonzero(stripe)[::2]:
        assert (m[i+2:i+6]==INK).all()
        edges[i+2:i+6]=True
    ink=tip|label|stripe|edges
    lo,hi=t.min(1),t.max(1)
    out=[]
    for kind,mask in [('cross',tip),('K7',label),('orange',stripe),('edge',edges)]:
        for side in (-1,1):
            idx=np.flatnonzero(mask&(t[:,0,2]*side>0))
            values=[]
            backing=set()
            verts=np.unique(t[idx].reshape(-1,3),axis=0)
            for i in idx:
                # Either winding can face outward. The coupons sit on the
                # upper fold in each half, so cast toward decreasing Y.
                d=n[i]/(2*a[i])
                if d[1]>0:d=-d
                assert d[1]<-.2
                ids=np.flatnonzero(~ink&np.all((lo<hi[i]+.10)&(hi>lo[i]-.10),axis=1))
                for p in t[i]:
                    k,b=nearest(p,d,t,ids)
                    values.append(b*1000)
                    backing.add(k)
            # For a whole triangle with all three corner projections inside
            # one support triangle, convexity bounds the interior offset too.
            print(f'{kind} {side:+}   {len(verts)} corners   '
                  f'{min(values):.6f}…{max(values):.6f} mm   support {sorted(backing)}')
            assert len(backing)==1 and min(values)>.99 and max(values)<1.01
            out.append([tier,kind,side,len(idx),len(verts),len(backing),
                        f'{min(values):.6f}',f'{max(values):.6f}'])
    assert sum(row[4] for row in out)==80
    return out


def main():
    buf=io.StringIO()
    writer=csv.writer(buf,lineterminator='\n')
    writer.writerow(['detail','mark','z_side','triangles','unique_corners',
                     'support_triangles','min_gap_mm','max_gap_mm'])
    for tier in range(3):
        writer.writerows(examine(tier))
    path=OUT/'Gannet.csv'
    if '--check' in sys.argv:
        assert path.read_text()==buf.getvalue()
    else:
        path.write_text(buf.getvalue())


if __name__=='__main__':
    main()
