"""Null geodesics outside a Schwarzschild body, in units of Schwarzschild radii.
Returns the extra polar angle beyond pi on the escaping branch.
Used to build an angular distortion curve for a manufactured lens.
"""
import math, sys
def bend(b):
    # u=Rs/r, u'' = 1.5 u**2 - u, inbound from infinity.
    u,v=0.0,1.0/b
    h=.001
    for i in range(21000):
        a=1.5*u*u-u
        s=u+h*.5*v; w=v+.5*h*a
        k=1.5*s*s-s
        j=u+.5*h*w; z=v+.5*h*k
        g=1.5*j*j-j
        r=u+h*z; y=v+h*g
        f=1.5*r*r-r
        n=u+h*(v+2*(w+z)+y)/6.
        v+=h*(a+2*(k+g)+f)/6.
        if n<0: return (i+u/(u-n))*h-math.pi
        if n>1: raise ArithmeticError('captured')
        u=n
    raise ArithmeticError('too close to photon orbit')
def batch(start=0,end=320):
    for i in range(start,end):
        b=(27./4.)**.5*(1+10**(-6+i/40.))
        print(f'{i} {b:.10f} {bend(b):.8f}')
if __name__=='__main__': batch(*map(int,sys.argv[1:]))
