#!/usr/bin/env python3
"""Transfer unexposed PFM plates to linear Rec. 709/sRGB-primary OpenEXR."""
from pathlib import Path
import argparse, csv, sys
import numpy as np
import OpenEXR

def read(p):
    with open(p,'rb') as f:
        assert f.readline().strip()==b'PF'
        w,h=map(int,f.readline().split())
        assert f.readline().strip()==b'-1.0'
        raw=np.fromfile(f,dtype='<f4').reshape(h,w,3)[::-1]
        if not np.isfinite(raw).all() or raw.min()<-1.e-5:
            raise ValueError('Invalid exposure in '+str(p))
        return np.ascontiguousarray(raw)

def convert(p,out,exposure):
    plate=read(p)
    # White is chromatically neutral at 8625 cd/m². The effective key
    # includes its own colour temperature and the receiver angle.
    metadata={'chromaticities':(.64,.33,.30,.60,.15,.06,.3127,.3290),
              'whiteLuminance':8625.,'comments':'TARE  /  '+p.stem+'  /  raw before camera exposure and film response'}
    if exposure is not None:
        metadata['cameraMultiplier']=float(exposure)
    exr=OpenEXR.File(metadata,{'RGB':plate})
    target=out/(p.stem+'.exr')
    exr.write(str(target))
    saved=OpenEXR.File(str(target)).channels()['RGB'].pixels
    np.testing.assert_array_equal(saved,plate)
    y=plate@np.array([.2126,.7152,.0722],np.float32)
    info=[p.stem,plate.shape[1],plate.shape[0],exposure or '']
    Q=[*np.quantile(y,[.5,.9,.98,.999]),y.max(),np.mean(y<.0003),np.mean(y>1.317)]
    return info+[f'{x:.7g}' for x in Q]
def main():
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument('files',nargs='+',type=Path)
    arg.add_argument('-o','--output',type=Path,default=Path('workshop/radiance'))
    arg.add_argument('--csv',type=Path,help='camera log from --csv in movie.cpp')
    opts=arg.parse_args()
    opts.output.mkdir(exist_ok=True,parents=True)
    exposure={}
    if opts.csv:
        from layout import timeline
        shots=timeline()
        with opts.csv.open() as f:
            for row in csv.DictReader(f):
                shot=int(row['shot'])
                local=int(row['frame'])-24*int(shots[shot]['start'])
                exposure[f'{shot:02}-{local:04}']=row['exposure']
    tab=csv.writer(sys.stdout,lineterminator='\n')
    tab.writerow('plate width height cameraMultiply medianY p90Y p98Y p999Y maximumY below0.0003 above1.317'.split())
    for p in opts.files:tab.writerow(convert(p,opts.output,exposure.get(p.stem)))
if __name__=='__main__':main()

