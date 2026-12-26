"""Five clipped cosine lobes fit to the July sky. Supply the binary output from bench.cpp."""
from pathlib import Path
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'physics'))
from fit_lights import sphere,unit,LUMA,fit

def estimate(path):
    light=np.fromfile(path,dtype='f4').reshape(-1,6)
    light=light[light[:,3:].max(axis=1)>0]
    u=3.147/8
    eye=np.array([46.194-7.383*u,5.91+2.33*u,27.23+1.586*u])
    c=-unit(np.array([104228.939,-12344.965,57674.845])+eye)
    s=unit(np.array([-.38,.9,-.18]))
    p=unit(np.array([.182,.976,-.12]))
    train=sphere(768,1.27)
    validate=sphere(1024,.49)
    cardinal=np.vstack([c,-c,s,-s,p,-p])
    normals=np.vstack([train,validate,cardinal])
    truth=np.zeros_like(normals)
    for part in np.array_split(light,1+len(light)//512):
        truth+=np.maximum(0,normals@part[:,:3].T)@part[:,3:]
    values=truth@LUMA*np.pi*8625
    count=5
    d,weights=fit(count,train,truth[:len(train)],False)
    estimate=np.maximum(0,normals@d.T)@weights
    y=estimate@LUMA*np.pi*8625
    error=(y-values)[len(train):-len(cardinal)]
    print('RMS, P95 absolute, worst, lux',np.sqrt(np.mean(error**2)),np.percentile(abs(error),95),abs(error).max())
    for v,w in zip(d,weights):
        print('{V(%+.6ff,%+.6ff,%+.6ff), V(%.7ff,%.7ff,%.7ff),sq(.213f)},'%(*v,*w))
    print('Cardinal true and predicted, lux')
    print(np.round(np.column_stack([values[-6:],y[-6:]]),1))

if __name__=='__main__':estimate(sys.argv[1])
