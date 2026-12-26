"""Test paired linear and neutral frames, before the delivery codec or creative grade.

Usage from repository root with the production environment loaded
python3 design/review/photometry/plates.py workshop/retest/new.csv workshop/retest
"""
from pathlib import Path
import sys, csv
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/"src"))
from layout import timeline
from PIL import Image

def read(filename):
    with open(filename, 'rb') as f:
        assert f.readline().strip()==b'PF'
        w,h=map(int,f.readline().split())
        assert float(f.readline())==-1.0
        return np.fromfile(f,'<f4').reshape(h,w,3)[::-1]

def monitor(x):
    x=np.where(x<.52,x,.52+.48*(1-np.exp((.52-x)/.48)))
    return np.rint(255*np.where(x<.0031308,12.92*x,1.055*x**(1./2.4)-.055)).astype('i2')

def log_roundtrip(x):
    codes=np.rint((1023/np.log(65537.))*np.log1p(256*np.clip(x,0,256)))
    return np.expm1(codes*(np.log(65537.)/1023))/256

def test(meta,directory):
    print('Frame  Width x Height  Exposure  Median linear Y  P99.9 Y   Max Y   Max monitor diff  Max log diff  Fraction above 256')
    timings=timeline()
    total=0
    with open(meta) as f: rows=list(csv.DictReader(f))
    for row in rows:
        exposure=float(row['exposure'])
        shot=int(row['shot'])
        local=int(row['frame'])-24*int(timings[shot]['start'])
        path=Path(directory)/f'{shot:02d}-{local:04d}.pfm'
        if not path.is_file():continue
        linear=read(path)
        assert linear.min()>=0 and np.isfinite(linear).all()
        y=linear@np.array([.2126,.7152,.0722],np.float32)
        im=np.asarray(Image.open(path.with_suffix('.ppm'))).astype('i2')
        x=linear*exposure
        rendered=monitor(x)
        error=np.abs(im-rendered).max()
        qerror=np.abs(monitor(log_roundtrip(x))-rendered).max()
        print(f'{path.stem} {im.shape[1]} x {im.shape[0]}  {exposure:.6f}   {np.median(y):.6f}   {np.percentile(y,99.9):.4f}   {y.max():.4f}     {error}   {qerror}   {np.mean(x.max(2)>256):.8%}')
        assert error<=1 and qerror<=1
        total+=y.size
    assert total>0, "No matching PFM shots"
    print(f"Pixels {total:,}")

if __name__=='__main__':test(*sys.argv[1:])
