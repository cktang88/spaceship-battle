"""An existence test for the incoming material at Edda.

This two-body inverse problem validates one central trajectory, independent
of the sky renderer. It does not predict a density, destruction or the
probability that a close approach occurs. All vectors are in km and seconds.
"""
from pathlib import Path
import csv
import math

MU=61591981.709
R0=(27719.642867,55888.793456,135751.332094)
V0=(19.765405413,-3.980501121,-2.397210909)
POLE=(.182,.976,-.12)
T0=307.
FORECAST=354.
GAP=1.996*60000.
ELAPSED=6.*86400.

def mag(v):
    return math.hypot(*v)

def unit(v):
    return scale(v,1./mag(v))

def dot(a,b):
    return sum(x*y for x,y in zip(a,b))

def add(*terms):
    return tuple(map(sum,zip(*terms)))

def scale(v,s):
    return tuple(x*s for x in v)

def sub(a,b):
    return add(a,scale(b,-1))

def cross(a,b):
    return tuple(a[i-2]*b[i-1]-a[i-1]*b[i-2] for i in range(3))

def port(t):
    n=math.sqrt(MU/mag(R0)**3)
    u=n*(t-T0)
    return (add(scale(R0,math.cos(u)),scale(V0,math.sin(u)/n)),
            add(scale(R0,-n*math.sin(u)),scale(V0,math.cos(u))))

def solve(target,duration):
    # Select a pericentre in an authored gap in the ring system. The incoming
    # branch returns shortly BEFORE its next pericentre, so its period is the
    # flight time plus the duration of the remaining small arc.
    radius=mag(target)
    T=duration
    for _ in range(20):
        a=(MU*(T/math.tau)**2)**(1/3)
        e=1-GAP/a
        E=math.acos((1-radius/a)/e)
        T=duration/(1-(E-e*math.sin(E))/math.tau)
    f=2*math.atan2(math.sqrt(1+e)*math.sin(E/2),math.sqrt(1-e)*math.cos(E/2))
    pole=unit(POLE)
    direction=unit(target)
    horiz=sub(direction,scale(pole,dot(direction,pole)))
    phi=math.acos(math.cos(f)/mag(horiz))
    node=add(scale(unit(horiz),math.cos(phi)),scale(cross(pole,unit(horiz)),math.sin(phi)))
    tangent=scale(sub(scale(node,math.cos(f)),direction),1/math.sin(f))
    vp=math.sqrt(MU*(2/GAP-1/a))
    return scale(node,GAP),scale(tangent,vp),T,e,a

def propagate(r,v,dt):
    # Independent forward propagation, now accepting an arbitrary launch
    # state. Solve Kepler's equation with bisection instead of the inverse
    # problem's fixed point iteration.
    h=cross(r,v)
    evec=sub(scale(cross(v,h),1/MU),unit(r))
    e=mag(evec)
    P=unit(evec)
    Q=cross(unit(h),P)
    a=1/(2/mag(r)-dot(v,v)/MU)
    assert a>0 and 0<e<1
    beta=math.sqrt(1-e*e)
    E0=math.atan2(dot(r,Q)/beta,dot(r,P)+a*e)
    rate=math.sqrt(MU/a**3)
    M=E0-e*math.sin(E0)+rate*dt
    lo=M-e
    hi=M+e
    for _ in range(70):
        trial=.5*(lo+hi)
        if trial-e*math.sin(trial)<M:
            lo=trial
        else:
            hi=trial
    E=.5*(lo+hi)
    pos=add(scale(P,a*(math.cos(E)-e)),scale(Q,a*beta*math.sin(E)))
    vel=scale(add(scale(P,-math.sin(E)),scale(Q,beta*math.cos(E))),a*rate/(1-e*math.cos(E)))
    return pos,vel

def report():
    target,station=port(FORECAST)
    r,v,T,e,a=solve(target,ELAPSED)
    p,u=propagate(r,v,ELAPSED)
    relative=sub(u,station)
    pole=unit(POLE)
    inclination=math.degrees(math.acos(dot(unit(cross(r,v)),pole)))
    plane=math.degrees(math.asin(abs(dot(unit(target),pole))))
    assert mag(sub(p,target))<1e-4
    assert abs(dot(r,pole))<1e-6
    assert T/2<ELAPSED<T
    out=[]
    def addrow(name,value,unit_name):
        out.append((name,f'{value:.9f}',unit_name))
    def addvec(name,vector,unit_name):
        for coord,value in zip("XYZ",vector):
            addrow(f'{name} {coord}',value,unit_name)
    addrow('Planet gravitational parameter',MU,'km³/s²')
    addrow('Forecast after opening',FORECAST,'s')
    addrow('Elapsed since breakup',ELAPSED,'s')
    addrow('Initial radius in ring gap',mag(r),'km')
    addrow('Initial height in ring coordinates',dot(r,pole),'km')
    addrow('Return radius',mag(p),'km')
    addrow('Return height above rings',dot(p,pole),'km')
    addrow('Period',T,'s')
    addrow('Remaining to next pericentre',T-ELAPSED,'s')
    addrow('Semimajor axis',a,'km')
    addrow('Other node radius at apocentre',a*(1+e),'km')
    addrow('Eccentricity',e,'ratio')
    addrow('Inclination to rings',inclination,'degrees')
    addrow('Least admissible inclination',plane,'degrees')
    addrow('Speed after breakup',mag(v),'km/s')
    addrow('Speed at port crossing',mag(u),'km/s')
    addrow('Port frame relative speed',mag(relative),'km/s')
    addrow('Forward integration miss',mag(sub(p,target))*1000,'m')
    addvec('Initial position',r,'km')
    addvec('Initial velocity',v,'km/s')
    addvec('Port position at forecast',target,'km')
    addvec('Port velocity at forecast',station,'km/s')
    addvec('Incoming relative velocity',relative,'km/s')
    # A 1 m/s small perturbation illustrates sensitivity to which part of the
    # breakup enters the port's orbit. No collisional-cascade model is implied.
    for name,direction in [('radial',unit(r)),('along orbit',unit(v)),('out of plane',unit(cross(r,v)))]:
        w=add(v,scale(direction,.001))
        delayed,_=propagate(r,w,ELAPSED)
        shift=sub(delayed,p)
        addrow('Change for 1 m/s '+name,mag(shift),'km')
        addrow('Cross-track change for 1 m/s '+name,mag(cross(shift,unit(relative))),'km')
    return out

if __name__=='__main__':
    rows=report()
    with Path(__file__).with_name('ReturnArc.csv').open('w',encoding='utf-8',newline='') as f:
        w=csv.writer(f)
        w.writerow(('quantity','value','unit'))
        w.writerows(rows)
    print('Central trajectory recovered. The debris density and extent remain assumptions.')
