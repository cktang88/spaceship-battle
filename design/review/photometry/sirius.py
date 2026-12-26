"""Infer the angular radius of a blackbody matching the receiving terminal's illumination."""
from pathlib import Path
from math import pi, asin, sin, tan, radians
import sys
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'physics'))
from photometry import blackbody

def main():
    y=np.dot([1.676,2.14,2.819],[.2126,.7152,.0722])
    illuminance=pi*8625*y
    cmf=np.loadtxt('workshop/transport/cie.csv',delimiter=',')
    print(f'Sirius terminal key {illuminance:.1f} lx')
    for kelvin in (9700,9800,9900,10000):
        luminance=blackbody(cmf,kelvin)[1]
        alpha=asin((illuminance/(pi*luminance))**.5)
        px=1920*tan(alpha)/tan(radians(58.9/2))
        print(f'{kelvin} K gives {alpha:.7f} rad radius, diameter {px:.2f} px at 58.9°, transferred yard disk {luminance*pi*sin(.00339)**2:.0f} lx')

if __name__=='__main__':main()
