"""One-zone heat cross-check for the carrier. Optional arguments give quiet and active control values."""
from math import log2
from sys import argv

def smooth(z):
    z=min(1,max(0,z))
    return z*z*(3-2*z)

def active(t):
    return smooth((t-132)/46)*smooth((251-t)/32)

def kelvin(u):
    return 715+605*u/.42 if u<.42 else 1320+250*(u-.42)/1.1

def check(idle,peak):
    def rejected(t):
        drive=idle+(peak-idle)*active(t)
        return 217.71*(kelvin(drive)/1320)**4
    dt=.01
    values=[rejected((i+.5)*dt) for i in range(round(307/dt))]
    base=206
    deficit=sum(base-q for q in values)*dt/1000
    penalty=sum(max(0,base-q) for q in values)*dt/1000
    heat=84.63+penalty
    print(f'{idle:.3f}…{peak:.3f} gives {kelvin(idle):.2f}…{kelvin(peak):.2f} K, minimum {min(values):.2f} GW, mean {sum(values)/len(values):.2f} GW')
    print(f'Additional net heat {deficit:.2f} TJ, load with credit {84.63+deficit:.2f} TJ, without credit {heat:.2f} TJ, headroom {106.25-heat:.2f} TJ')

if __name__=='__main__':
    if len(argv)==3:check(float(argv[1]),float(argv[2]))
    else:
        check(.14,.50)
        check(.42,.50)
        check(.42,.42)
    for exposure in (.571,1,1.29):
        # ISO 100 reflected light calibration K = 12.5, assume 18% camera grey
        # on the linear camera plane. A 165 degree shutter integrates for 165/8640 s.
        L=.18*8625/exposure
        ev=log2(L*100/12.5)
        N=(2**ev*165/8640)**.5
        print(f'E={exposure:.3f} maps grey {L:.1f} cd/m² to EV100 {ev:.2f}, T/{N:.1f} at 165°')

