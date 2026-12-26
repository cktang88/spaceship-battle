"""Directional hemi-reflectance of the brightest white chip and a response bound."""
from pathlib import Path
import numpy as np
def response(r,v,n=8192):
    q=(np.arange(n)+.5)/n
    a=2*np.pi*.618033988749894848*np.arange(n)
    X=np.cos(a)
    h2=r**4+2.87e-6
    x=np.sqrt(1-v*v)
    nl=np.sqrt(1-q)
    vh=np.sqrt(np.maximum(0,.5+.5*(X*np.sqrt(q)*x+nl*v)))
    trans=.966*(1-(1-vh)**5)
    factor=trans.mean()
    t=h2*q/(1-q)
    hz=np.sqrt(1/(1+t))
    vh=hz*(v+x*X*np.sqrt(t))
    nl=2*hz*vh-v
    use=(vh>0)&(nl>0)
    nl=nl[use]
    vh=vh[use]
    gl=nl*np.sqrt(v*v*(1-h2)+h2)
    gv=v*np.sqrt(nl**2*(1-h2)+h2)
    fresnel=.034+.966*(1-vh)**5
    energy=(fresnel*nl*2*vh/(hz[use]*(gl+gv))).sum()/n
    return factor,energy
def allowed(r,v):
    trans,energy=response(r,v)
    return (1-energy)/trans
def test():
    V=[1,.5,.3,.2,.1,.05,.01,.002,.0002]
    print('Maximum white albedo permitted vs cosines',V)
    for r in (.188,.24,.32,.38,.42,.46,.48,.52,.58,.64,.7,.8):
        print(r,np.round([allowed(r,v) for v in V],3))
    grid=np.linspace(.188,.9,24)
    caps=np.minimum(.94,1-.643*np.exp(-4*(grid-.188)))
    margins=[allowed(r,v)-cap for r,cap in zip(grid,caps) for v in V]
    print('Worst margin at 24 roughnesses × 9 view cosines',min(margins))
    assert min(margins)>0

def map_check():
    file=Path('workshop/maps/plating0.f')
    tex=np.memmap(file,'<f4','r',shape=(2048,2048,5))
    rng=np.random.default_rng(738)
    x,y=rng.integers(0,2048,(2,200000))
    a=tex[y,x];b=tex[((1.73-x*.227/2048)*2048).astype(int)%2048,((1.73+y*.227/2048)*2048).astype(int)%2048]
    # Shading of the remaining tiled yard surfaces at full coverage.
    u=(a[:,0]*(.95*.27+.73*b[:,0])*.8+.2)
    albedo=np.minimum(.94,(223/255)**2.2*u)
    rough=np.clip(.464+.39*a[:,3]+.19*b[:,3],.188,.9)
    print('Unscaled white albedo and roughness 1%,50%,99%',np.percentile(albedo,[1,50,99]),np.percentile(rough,[1,50,99]))
    for v in (.5,.2,.1,.05,.01,.002):
        r=np.linspace(.188,.90,50)
        lim=np.array([allowed(k,v) for k in r])
        for tint in (1,1.2):
            z=np.maximum(0,np.minimum(.94,albedo*tint)-np.interp(rough,r,lim))
            print(f'cos {v:5.3f}, tint {tint:4.2f}, exceedance fraction {np.mean(z>0):.3%}, mean across all samples {z.mean():.5f}')
if __name__=='__main__':
    test();map_check()
