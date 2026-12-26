"""Fit Edda and its rings independently to diffuse irradiance over receiver normals.

The input is the optional final argument to skylight.cpp. Each nine-float row stores
a direction, then disk and ring colors, each already weighted by solid angle / π.
"""
from argparse import ArgumentParser
from pathlib import Path
import numpy as np
from scipy.optimize import least_squares, nnls

LUMA = np.array([.2126,.7152,.0722])
KEY = LUMA @ np.array([1.48,1.29,1.103])

def unit(v):
    return v/np.linalg.norm(v,axis=-1,keepdims=True)

def sphere(count,phase):
    i = np.arange(count)+.5
    y = 1-2*i/count
    r = np.sqrt(1-y*y)
    phi = np.pi*(3-np.sqrt(5))*i+phase
    return np.stack([r*np.cos(phi),y,r*np.sin(phi)],axis=1)

def irradiance(samples,normals):
    total = np.zeros((len(normals),6))
    for block in np.array_split(samples,1+len(samples)//1024):
        total += np.maximum(normals@block[:,:3].T,0)@block[:,3:]
    return total

def fit(count,normals,colors,disk):
    # A vector of length L_709 represents L_709 max(n·d,0) in one clamped cosine.
    target = colors@LUMA
    def residual(x):
        return np.maximum(normals@x.reshape(-1,3).T,0).sum(1)-target
    def jacobian(x):
        mask = normals@x.reshape(-1,3).T > 0
        return (mask[:,:,None]*normals[:,None,:]).reshape(len(normals),-1)
    rng = np.random.default_rng(314159)
    best = None
    for _ in range(8):
        if disk:
            start = unit(np.array([[-.277,-.195,-.941]])+rng.normal(0,.20,size=(count,3)))*(.012/count)
        else:
            start = unit(np.array([[-.25,-.779,-.575]])+rng.normal(0,.49,size=(count,3)))*(.020/count)
        trial = least_squares(residual,start.ravel(),jac=jacobian,ftol=1e-9,xtol=1e-9)
        if trial.success and (best is None or trial.cost<best.cost):
            best = trial
    if best is None:
        raise RuntimeError('Direction fit failed')
    directions = unit(best.x.reshape(-1,3))
    columns = np.maximum(normals@directions.T,0)
    # With directions fixed, fit nonnegative RGB weights independently.
    weights = np.column_stack([nnls(columns,c)[0] for c in colors.T])
    return directions,weights

def calibrate(path):
    samples = np.fromfile(path,dtype='f4').reshape(-1,9)
    if len(samples)==0 or not np.isfinite(samples).all():
        raise ValueError('Missing or invalid directional samples')
    train = sphere(1024,1.32)
    check = sphere(1554,2.16)
    sky = irradiance(samples,np.vstack([train,check]))
    disk = fit(1,train,sky[:len(train),:3],True)
    rings = fit(4,train,sky[:len(train),3:],False)
    directions = np.vstack([disk[0],rings[0]])
    weights = np.vstack([disk[1],rings[1]])
    predicted = np.maximum(check@directions.T,0)@weights
    actual = sky[len(train):,:3]+sky[len(train):,3:]
    error = (predicted-actual)@LUMA/KEY
    print('Luminance errors as fractions of key on 1,554 holdout normals')
    print(f'RMS {np.sqrt(np.mean(error**2)):.7f}, P95 |error| {np.percentile(abs(error),95):.7f}, '
          f'max |error| {abs(error).max():.7f}')
    for direction,rgb in zip(directions,weights):
        print('{V(%+.6ff,%+.6ff,%+.6ff), V(%.7ff,%.7ff,%.7ff)},'%(*direction,*rgb))
    if np.sqrt(np.mean(error**2))>=.0005:
        raise RuntimeError('Fitted diffuse error exceeds 0.05% of the stellar key')

if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('samples',type=Path)
    calibrate(parser.parse_args().samples)
